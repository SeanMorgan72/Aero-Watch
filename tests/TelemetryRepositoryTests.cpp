#include "TelemetryRepository.h"
#include "TelemetryRecord.h"
#include "Alert.h"
#include "HistoricalRetrieval.h"

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <vector>

using aerowatch::MySqlConfig;
using aerowatch::MySqlConnection;
using aerowatch::MySqlParameter;
using aerowatch::MySqlTelemetryRepository;
using aerowatch::TelemetryRecord;
using aerowatch::Alert;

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
    bool queryPrepared(
        const std::string& sql,
        const std::vector<MySqlParameter>& parameters,
        std::vector<aerowatch::MySqlQueryRow>& rows) override {
        querySql = sql;
        queryParameters = parameters;
        if (failQuery) {
            error = "database query failed";
            return false;
        }
        rows = queryRows;
        return true;
    }
    std::string lastError() const override { return error; }

    bool connected = false;
    bool failConnect = false;
    bool failDatabaseSelect = false;
    bool failStatements = false;
    bool failInsert = false;
    bool failCommit = false;
    bool failQuery = false;
    std::string selectedDatabase;
    std::string preparedSql;
    std::string error;
    std::vector<std::string> statements;
    std::vector<MySqlParameter> preparedParameters;
    std::string querySql;
    std::vector<MySqlParameter> queryParameters;
    std::vector<aerowatch::MySqlQueryRow> queryRows;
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

TEST(TelemetryRepositoryTests, InitializationCreatesAlertsTable) {
    auto connection = std::make_unique<FakeMySqlConnection>();
    FakeMySqlConnection* fake = connection.get();
    MySqlTelemetryRepository repository(MySqlConfig{}, std::move(connection));

    ASSERT_TRUE(repository.initialize());
    ASSERT_GE(fake->statements.size(), 3u);
    EXPECT_NE(fake->statements[2].find(
                  "CREATE TABLE IF NOT EXISTS alerts"), std::string::npos);
    EXPECT_NE(fake->statements[2].find("alert_id VARCHAR(64)"),
              std::string::npos);
    EXPECT_NE(fake->statements[2].find("PRIMARY KEY (alert_id)"),
              std::string::npos);
    EXPECT_NE(fake->statements[2].find("recorded_value DOUBLE"),
              std::string::npos);
    EXPECT_NE(fake->statements[2].find("severity VARCHAR(16)"),
              std::string::npos);
}

TEST(TelemetryRepositoryTests, ValidAlertUsesPreparedInsertAndPreservesFields) {
    auto connection = std::make_unique<FakeMySqlConnection>();
    FakeMySqlConnection* fake = connection.get();
    MySqlTelemetryRepository repository(MySqlConfig{}, std::move(connection));

    Alert alert("ALERT-42",
                "TEMP-000001",
                "2026-12-23T12:00:00Z",
                "TEMPERATURE",
                35.5,
                20.0,
                30.0,
                "HIGH",
                "Sensor TEMP-000001 recorded value 35.5, above the maximum threshold 30.");

    ASSERT_TRUE(repository.storeAlert(alert));
    EXPECT_NE(fake->preparedSql.find("INSERT INTO alerts"),
              std::string::npos);
    ASSERT_EQ(fake->preparedParameters.size(), 9u);
    EXPECT_EQ(fake->preparedParameters[0].stringValue, "ALERT-42");
    EXPECT_EQ(fake->preparedParameters[1].stringValue, "TEMP-000001");
    EXPECT_EQ(fake->preparedParameters[2].stringValue,
              "2026-12-23T12:00:00Z");
    EXPECT_EQ(fake->preparedParameters[3].stringValue, "TEMPERATURE");
    EXPECT_DOUBLE_EQ(fake->preparedParameters[4].doubleValue, 35.5);
    EXPECT_DOUBLE_EQ(fake->preparedParameters[5].doubleValue, 20.0);
    EXPECT_DOUBLE_EQ(fake->preparedParameters[6].doubleValue, 30.0);
    EXPECT_EQ(fake->preparedParameters[7].stringValue, "HIGH");
    EXPECT_EQ(fake->preparedParameters[8].stringValue,
              "Sensor TEMP-000001 recorded value 35.5, above the maximum threshold 30.");
}

TEST(TelemetryRepositoryTests, InvalidAlertIsRejectedWithoutDatabaseCall) {
    auto connection = std::make_unique<FakeMySqlConnection>();
    FakeMySqlConnection* fake = connection.get();
    MySqlTelemetryRepository repository(MySqlConfig{}, std::move(connection));

    Alert alert("ALERT-42",
                "bad",
                "2026-12-23T12:00:00Z",
                "TEMPERATURE",
                35.5,
                20.0,
                30.0,
                "HIGH",
                "description");

    EXPECT_FALSE(repository.storeAlert(alert));
    EXPECT_EQ(repository.lastError(), "invalid alert");
    EXPECT_TRUE(fake->preparedSql.empty());
}

TEST(TelemetryRepositoryTests, AlertInsertFailureIsReported) {
    auto connection = std::make_unique<FakeMySqlConnection>();
    FakeMySqlConnection* fake = connection.get();
    fake->failInsert = true;
    MySqlTelemetryRepository repository(MySqlConfig{}, std::move(connection));

    Alert alert("ALERT-42",
                "TEMP-000001",
                "2026-12-23T12:00:00Z",
                "TEMPERATURE",
                35.5,
                20.0,
                30.0,
                "HIGH",
                "description");

    EXPECT_FALSE(repository.storeAlert(alert));
    EXPECT_EQ(repository.lastError(), "database insert failed");
}

TEST(TelemetryRepositoryTests, StoreAllAlertsUsesTransaction) {
    auto connection = std::make_unique<FakeMySqlConnection>();
    FakeMySqlConnection* fake = connection.get();
    MySqlTelemetryRepository repository(MySqlConfig{}, std::move(connection));

    std::vector<Alert> alerts{
        Alert("ALERT-42", "TEMP-000001",
              "2026-12-23T12:00:00Z", "TEMPERATURE",
              35.5, 20.0, 30.0, "HIGH", "first"),
        Alert("ALERT-43", "PRESS-000002",
              "2026-12-23T12:00:01Z", "PRESSURE",
              1025.0, 980.0, 1020.0, "MEDIUM", "second")};

    ASSERT_TRUE(repository.storeAllAlerts(alerts));
    EXPECT_EQ(fake->statements[0], "START TRANSACTION");
    EXPECT_EQ(fake->statements[1], "COMMIT");
}

TEST(TelemetryRepositoryTests, RetrieveTelemetryBySensorUsesPreparedParameter) {
    auto connection = std::make_unique<FakeMySqlConnection>();
    FakeMySqlConnection* fake = connection.get();
    fake->queryRows = {
        {{"TEMP-000001", "2026-12-23T12:00:00Z", "TEMPERATURE", "25.5"}}};
    MySqlTelemetryRepository repository(MySqlConfig{}, std::move(connection));

    std::vector<TelemetryRecord> records;
    ASSERT_TRUE(repository.retrieveTelemetryBySensorId("TEMP-000001", records));
    ASSERT_EQ(records.size(), 1u);
    EXPECT_EQ(records[0].sensorId(), "TEMP-000001");
    EXPECT_EQ(records[0].timestamp(), "2026-12-23T12:00:00Z");
    EXPECT_EQ(records[0].sensorType(), "TEMPERATURE");
    EXPECT_DOUBLE_EQ(records[0].value(), 25.5);
    EXPECT_NE(fake->querySql.find("WHERE sensor_id = ?"), std::string::npos);
    ASSERT_EQ(fake->queryParameters.size(), 1u);
    EXPECT_EQ(fake->queryParameters[0].stringValue, "TEMP-000001");
}

TEST(TelemetryRepositoryTests, InvalidSensorQueryIsRejected) {
    auto connection = std::make_unique<FakeMySqlConnection>();
    FakeMySqlConnection* fake = connection.get();
    MySqlTelemetryRepository repository(MySqlConfig{}, std::move(connection));

    std::vector<TelemetryRecord> records;
    EXPECT_FALSE(repository.retrieveTelemetryBySensorId("TEMP'; DROP TABLE", records));
    EXPECT_EQ(repository.lastError(), "invalid sensor_id");
    EXPECT_TRUE(fake->querySql.empty());
}

TEST(TelemetryRepositoryTests, RetrieveAlertsReturnsCompleteAlertDetails) {
    auto connection = std::make_unique<FakeMySqlConnection>();
    FakeMySqlConnection* fake = connection.get();
    fake->queryRows = {{
        {"ALERT-42", "TEMP-000001", "2026-12-23T12:00:00Z",
         "TEMPERATURE", "35.5", "20", "30", "HIGH", "too hot"}}};
    MySqlTelemetryRepository repository(MySqlConfig{}, std::move(connection));

    std::vector<Alert> alerts;
    ASSERT_TRUE(repository.retrieveAllAlerts(alerts));
    ASSERT_EQ(alerts.size(), 1u);
    EXPECT_EQ(alerts[0].alertId(), "ALERT-42");
    EXPECT_EQ(alerts[0].sensorId(), "TEMP-000001");
    EXPECT_EQ(alerts[0].timestamp(), "2026-12-23T12:00:00Z");
    EXPECT_EQ(alerts[0].severity(), "HIGH");
    EXPECT_DOUBLE_EQ(alerts[0].recordedValue(), 35.5);
    EXPECT_NE(fake->querySql.find("FROM alerts"), std::string::npos);
}

TEST(TelemetryRepositoryTests, QueryFailureIsReported) {
    auto connection = std::make_unique<FakeMySqlConnection>();
    FakeMySqlConnection* fake = connection.get();
    fake->failQuery = true;
    MySqlTelemetryRepository repository(MySqlConfig{}, std::move(connection));

    std::vector<TelemetryRecord> records;
    EXPECT_FALSE(repository.retrieveTelemetryBySensorId("TEMP-000001", records));
    EXPECT_EQ(repository.lastError(), "database query failed");
}

TEST(TelemetryRepositoryTests, JSONOutputUsesConsistentEnvelope) {
    TelemetryRecord telemetry("TEMP-000001", "2026-12-23T12:00:00Z",
                              "TEMPERATURE", 25.5);
    Alert alert("ALERT-42", "TEMP-000001", "2026-12-23T12:00:00Z",
                "TEMPERATURE", 35.5, 20.0, 30.0, "HIGH", "too hot");

    const std::string telemetryJson =
        aerowatch::telemetryQueryResultToJson({telemetry});
    const std::string alertJson =
        aerowatch::alertQueryResultToJson({alert});

    EXPECT_NE(telemetryJson.find("\"ok\":true"), std::string::npos);
    EXPECT_NE(telemetryJson.find("\"count\":1"), std::string::npos);
    EXPECT_NE(telemetryJson.find("\"sensor_id\":\"TEMP-000001\""),
              std::string::npos);
    EXPECT_NE(telemetryJson.find("\"timestamp\":\"2026-12-23T12:00:00Z\""),
              std::string::npos);
    EXPECT_NE(alertJson.find("\"alert_id\":\"ALERT-42\""), std::string::npos);
    EXPECT_NE(alertJson.find("\"recorded_value\":35.5"), std::string::npos);
    EXPECT_NE(aerowatch::queryErrorToJson("bad request").find("\"ok\":false"),
              std::string::npos);
}
