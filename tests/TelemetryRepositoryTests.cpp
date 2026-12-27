#include "TelemetryRepository.h"
#include "TelemetryRecord.h"

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <vector>

using aerowatch::MySqlConfig;
using aerowatch::MySqlConnection;
using aerowatch::MySqlParameter;
using aerowatch::MySqlTelemetryRepository;
using aerowatch::TelemetryRecord;

namespace {

class FakeMySqlConnection : public MySqlConnection {
public:
    bool connect(const MySqlConfig&) override {
        connected = true;
        return !failConnect;
    }
    bool selectDatabase(const std::string& database) override {
        selectedDatabase = database;
        if (failDatabaseSelect) {
            error = "database select failed";
            return false;
        }
        return true;
    }
    bool execute(const std::string& sql) override {
        statements.push_back(sql);
        if (failStatements && sql.find("CREATE") != std::string::npos) {
            error = "CREATE failed";
            return false;
        }
        if (failCommit && sql == "COMMIT") {
            error = "COMMIT failed";
            return false;
        }
        return true;
    }
    bool executePrepared(
        const std::string& sql,
        const std::vector<MySqlParameter>& parameters) override {
        preparedSql = sql;
        preparedParameters = parameters;
        if (failInsert) {
            error = "database insert failed";
            return false;
        }
        return true;
    }
    std::string lastError() const override { return error; }

    bool connected = false;
    bool failConnect = false;
    bool failDatabaseSelect = false;
    bool failStatements = false;
    bool failInsert = false;
    bool failCommit = false;
    std::string selectedDatabase;
    std::string preparedSql;
    std::string error;
    std::vector<std::string> statements;
    std::vector<MySqlParameter> preparedParameters;
};

std::unique_ptr<FakeMySqlConnection> fakeRepository(
    FakeMySqlConnection*& fake,
    MySqlTelemetryRepository*& repository) {
    auto connection = std::make_unique<FakeMySqlConnection>();
    fake = connection.get();
    MySqlConfig config;
    config.database = "aerowatch";
    auto owned = std::make_unique<MySqlTelemetryRepository>(
        config, std::move(connection));
    repository = owned.get();
    return connection;
}

} // namespace

TEST(TelemetryRepositoryTests, InitializationCreatesDatabaseAndTelemetryTable) {
    auto connection = std::make_unique<FakeMySqlConnection>();
    FakeMySqlConnection* fake = connection.get();
    MySqlConfig config;
    config.database = "aerowatch";
    MySqlTelemetryRepository repository(config, std::move(connection));

    EXPECT_TRUE(repository.initialize());
    EXPECT_TRUE(fake->connected);
    EXPECT_EQ(fake->selectedDatabase, "aerowatch");
    ASSERT_GE(fake->statements.size(), 2u);
    EXPECT_NE(fake->statements[0].find("CREATE DATABASE"), std::string::npos);
    EXPECT_NE(fake->statements[1].find("CREATE TABLE IF NOT EXISTS telemetry"),
              std::string::npos);
    EXPECT_NE(fake->statements[1].find("telemetry_id BIGINT UNSIGNED"),
              std::string::npos);
    EXPECT_NE(fake->statements[1].find("sensor_id VARCHAR(32)"),
              std::string::npos);
    EXPECT_NE(fake->statements[1].find("timestamp VARCHAR(35)"),
              std::string::npos);
    EXPECT_NE(fake->statements[1].find("sensor_type VARCHAR(16)"),
              std::string::npos);
    EXPECT_NE(fake->statements[1].find("value DOUBLE"),
              std::string::npos);
}

TEST(TelemetryRepositoryTests, ValidRecordUsesPreparedInsertAndPreservesFields) {
    auto connection = std::make_unique<FakeMySqlConnection>();
    FakeMySqlConnection* fake = connection.get();
    MySqlTelemetryRepository repository(MySqlConfig{}, std::move(connection));

    TelemetryRecord record("TEMP-000001", "2026-12-23T12:00:00Z",
                           "TEMPERATURE", 25.5);
    ASSERT_TRUE(repository.store(record));
    EXPECT_NE(fake->preparedSql.find("VALUES (?, ?, ?, ?)"),
              std::string::npos);
    ASSERT_EQ(fake->preparedParameters.size(), 4u);
    EXPECT_EQ(fake->preparedParameters[0].stringValue, "TEMP-000001");
    EXPECT_EQ(fake->preparedParameters[1].stringValue,
              "2026-12-23T12:00:00Z");
    EXPECT_EQ(fake->preparedParameters[2].stringValue, "TEMPERATURE");
    EXPECT_DOUBLE_EQ(fake->preparedParameters[3].doubleValue, 25.5);
}

TEST(TelemetryRepositoryTests, InvalidRecordIsRejectedWithoutDatabaseCall) {
    auto connection = std::make_unique<FakeMySqlConnection>();
    FakeMySqlConnection* fake = connection.get();
    MySqlTelemetryRepository repository(MySqlConfig{}, std::move(connection));

    TelemetryRecord record("bad", "2026-12-23T12:00:00Z",
                           "TEMPERATURE", 25.5);
    EXPECT_FALSE(repository.store(record));
    EXPECT_EQ(repository.lastError(), "invalid telemetry record");
    EXPECT_TRUE(fake->preparedSql.empty());
}

TEST(TelemetryRepositoryTests, DatabaseInsertFailureIsReported) {
    auto connection = std::make_unique<FakeMySqlConnection>();
    FakeMySqlConnection* fake = connection.get();
    fake->failInsert = true;
    MySqlTelemetryRepository repository(MySqlConfig{}, std::move(connection));

    TelemetryRecord record("TEMP-000001", "2026-12-23T12:00:00Z",
                           "TEMPERATURE", 25.5);
    EXPECT_FALSE(repository.store(record));
    EXPECT_EQ(repository.lastError(), "database insert failed");
}

TEST(TelemetryRepositoryTests, DatabaseInitializationFailureIsReported) {
    auto connection = std::make_unique<FakeMySqlConnection>();
    FakeMySqlConnection* fake = connection.get();
    fake->failDatabaseSelect = true;
    MySqlTelemetryRepository repository(MySqlConfig{}, std::move(connection));

    EXPECT_FALSE(repository.initialize());
    EXPECT_EQ(repository.lastError(), "database select failed");
}
