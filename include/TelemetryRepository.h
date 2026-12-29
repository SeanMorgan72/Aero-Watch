#pragma once

/**
 * @file TelemetryRepository.h
 * @brief Declares the telemetry persistence interface and MySQL implementation.
 */

#include "TelemetryRecord.h"
#include "Alert.h"

#include <memory>
#include <string>
#include <vector>

namespace aerowatch {

struct MySqlConfig {
    std::string host = "127.0.0.1";
    unsigned int port = 3306;
    std::string database = "aerowatch";
    std::string username = "django_user";
    std::string password = "M1C@W0rk";

    static MySqlConfig fromEnvironment();
};

struct MySqlParameter {
    enum class Type { STRING, DOUBLE };

    Type type;
    std::string stringValue;
    double doubleValue = 0.0;

    static MySqlParameter string(std::string value);
    static MySqlParameter number(double value);
};

struct MySqlQueryRow {
    std::vector<std::string> columns;
};

class MySqlConnection {
public:
    virtual ~MySqlConnection() = default;
    virtual bool connect(const MySqlConfig& config) = 0;
    virtual bool selectDatabase(const std::string& database) = 0;
    virtual bool execute(const std::string& sql) = 0;
    virtual bool executePrepared(
        const std::string& sql,
        const std::vector<MySqlParameter>& parameters) = 0;
    virtual bool queryPrepared(
        const std::string& sql,
        const std::vector<MySqlParameter>& parameters,
        std::vector<MySqlQueryRow>& rows) {
        (void)sql;
        (void)parameters;
        (void)rows;
        return false;
    }
    virtual std::string lastError() const = 0;
};

class TelemetryRepository {
public:
    virtual ~TelemetryRepository() = default;
    virtual bool initialize() = 0;
    virtual bool store(const TelemetryRecord& record) = 0;
    virtual bool storeAll(const std::vector<TelemetryRecord>& records) = 0;
    virtual bool storeAlert(const Alert& alert) = 0;
    virtual bool storeAllAlerts(const std::vector<Alert>& alerts) = 0;
    virtual bool retrieveTelemetryBySensorId(
        const std::string& sensorId,
        std::vector<TelemetryRecord>& records) = 0;
    virtual bool retrieveAllAlerts(std::vector<Alert>& alerts) = 0;
    virtual bool retrieveAlertsBySensorId(
        const std::string& sensorId,
        std::vector<Alert>& alerts) = 0;
    virtual std::string lastError() const = 0;
};

class MySqlTelemetryRepository : public TelemetryRepository {
public:
    explicit MySqlTelemetryRepository(MySqlConfig config);
    explicit MySqlTelemetryRepository(
        MySqlConfig config,
        std::unique_ptr<MySqlConnection> connection);

    bool initialize() override;
    bool store(const TelemetryRecord& record) override;
    bool storeAll(const std::vector<TelemetryRecord>& records) override;
    bool storeAlert(const Alert& alert) override;
    bool storeAllAlerts(const std::vector<Alert>& alerts) override;
    bool retrieveTelemetryBySensorId(
        const std::string& sensorId,
        std::vector<TelemetryRecord>& records) override;
    bool retrieveAllAlerts(std::vector<Alert>& alerts) override;
    bool retrieveAlertsBySensorId(
        const std::string& sensorId,
        std::vector<Alert>& alerts) override;
    bool getTelemetryBySensorId(
        const std::string& sensorId,
        std::vector<TelemetryRecord>& records);
    bool getHistoricalAlerts(std::vector<Alert>& alerts);
    std::string lastError() const override;

private:
    MySqlConfig config_;
    std::unique_ptr<MySqlConnection> connection_;
    std::string lastError_;
};

} // namespace aerowatch
