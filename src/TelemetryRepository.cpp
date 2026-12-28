#include "TelemetryRepository.h"

#include <mysql/mysql.h>

#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace aerowatch {
namespace {

bool validDatabaseIdentifier(const std::string& value) {
    if (value.empty() || value.size() > 64) {
        return false;
    }
    for (char character : value) {
        if (!((character >= 'A' && character <= 'Z')
              || (character >= 'a' && character <= 'z')
              || (character >= '0' && character <= '9')
              || character == '_' || character == '$')) {
            return false;
        }
    }
    return true;
}

std::string environment(const char* name, const std::string& fallback) {
    const char* value = std::getenv(name);
    return value == nullptr || value[0] == '\0' ? fallback : value;
}

unsigned int environmentPort() {
    const std::string value =
        environment("AEROWATCH_MYSQL_PORT", "3306");
    try {
        unsigned long port = std::stoul(value);
        if (port == 0 || port > 65535) {
            return 3306;
        }
        return static_cast<unsigned int>(port);
    } catch (...) {
        return 3306;
    }
}

class NativeMySqlConnection : public MySqlConnection {
public:
    NativeMySqlConnection() : mysql_(mysql_init(nullptr)) {}

    ~NativeMySqlConnection() override {
        if (mysql_ != nullptr) {
            mysql_close(mysql_);
        }
    }

    bool connect(const MySqlConfig& config) override {
        if (mysql_ == nullptr) {
            lastError_ = "unable to initialize MySQL client";
            return false;
        }
        MYSQL* connected = mysql_real_connect(
            mysql_, config.host.c_str(), config.username.c_str(),
            config.password.c_str(), nullptr,
            config.port, nullptr, CLIENT_FOUND_ROWS);
        if (connected == nullptr) {
            lastError_ = mysql_error(mysql_);
            return false;
        }
        return true;
    }

    bool selectDatabase(const std::string& database) override {
        if (mysql_select_db(mysql_, database.c_str()) != 0) {
            lastError_ = mysql_error(mysql_);
            return false;
        }
        return true;
    }

    bool execute(const std::string& sql) override {
        if (mysql_real_query(mysql_, sql.c_str(),
                             static_cast<unsigned long>(sql.size())) != 0) {
            lastError_ = mysql_error(mysql_);
            return false;
        }
        return true;
    }

    bool executePrepared(
        const std::string& sql,
        const std::vector<MySqlParameter>& parameters) override {
        MYSQL_STMT* statement = mysql_stmt_init(mysql_);
        if (statement == nullptr) {
            lastError_ = "unable to allocate MySQL prepared statement";
            return false;
        }

        bool success = false;
        std::vector<MYSQL_BIND> binds(parameters.size());
        std::vector<unsigned long> lengths(parameters.size());
        if (mysql_stmt_prepare(statement, sql.c_str(),
                               static_cast<unsigned long>(sql.size())) == 0) {
            for (std::size_t index = 0; index < parameters.size(); ++index) {
                MYSQL_BIND& bind = binds[index];
                std::memset(&bind, 0, sizeof(bind));
                if (parameters[index].type == MySqlParameter::Type::STRING) {
                    bind.buffer_type = MYSQL_TYPE_STRING;
                    bind.buffer =
                        const_cast<char*>(parameters[index].stringValue.c_str());
                    lengths[index] =
                        static_cast<unsigned long>(parameters[index].stringValue.size());
                    bind.length = &lengths[index];
                    bind.buffer_length = lengths[index];
                } else {
                    bind.buffer_type = MYSQL_TYPE_DOUBLE;
                    bind.buffer =
                        const_cast<double*>(&parameters[index].doubleValue);
                }
            }
            if (mysql_stmt_bind_param(statement, binds.data()) == 0
                && mysql_stmt_execute(statement) == 0) {
                success = true;
            } else {
                lastError_ = mysql_stmt_error(statement);
            }
        } else {
            lastError_ = mysql_stmt_error(statement);
        }
        mysql_stmt_close(statement);
        return success;
    }

    std::string lastError() const override {
        return lastError_;
    }

private:
    MYSQL* mysql_;
    std::string lastError_;
};

} // namespace

MySqlParameter MySqlParameter::string(std::string value) {
    MySqlParameter parameter;
    parameter.type = Type::STRING;
    parameter.stringValue = std::move(value);
    return parameter;
}

MySqlParameter MySqlParameter::number(double value) {
    MySqlParameter parameter;
    parameter.type = Type::DOUBLE;
    parameter.doubleValue = value;
    return parameter;
}

MySqlConfig MySqlConfig::fromEnvironment() {
    MySqlConfig config;
    config.host = environment("AEROWATCH_MYSQL_HOST", config.host);
    config.port = environmentPort();
    config.database = environment("AEROWATCH_MYSQL_DATABASE", config.database);
    config.username = environment("AEROWATCH_MYSQL_USER", config.username);
    config.password = environment("AEROWATCH_MYSQL_PASSWORD", "");
    return config;
}

MySqlTelemetryRepository::MySqlTelemetryRepository(MySqlConfig config)
    : config_(std::move(config)),
      connection_(std::make_unique<NativeMySqlConnection>()) {}

MySqlTelemetryRepository::MySqlTelemetryRepository(
    MySqlConfig config,
    std::unique_ptr<MySqlConnection> connection)
    : config_(std::move(config)),
      connection_(std::move(connection)) {}

bool MySqlTelemetryRepository::initialize() {
    lastError_.clear();
    if (!validDatabaseIdentifier(config_.database)) {
        lastError_ = "invalid MySQL database name";
        return false;
    }
    if (!connection_->connect(config_)) {
        lastError_ = connection_->lastError();
        return false;
    }

    const std::string createDatabase =
        "CREATE DATABASE IF NOT EXISTS `" + config_.database
        + "` CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci";
    if (!connection_->execute(createDatabase)) {
        lastError_ = connection_->lastError();
        return false;
    }
    if (!connection_->selectDatabase(config_.database)) {
        lastError_ = connection_->lastError();
        return false;
    }

    const std::string createTable = R"SQL(
CREATE TABLE IF NOT EXISTS telemetry (
    telemetry_id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT,
    sensor_id VARCHAR(32) NOT NULL,
    timestamp VARCHAR(35) NOT NULL,
    sensor_type VARCHAR(16) NOT NULL,
    value DOUBLE NOT NULL,
    PRIMARY KEY (telemetry_id),
    INDEX idx_telemetry_sensor_id (sensor_id),
    INDEX idx_telemetry_timestamp (timestamp),
    CONSTRAINT chk_telemetry_sensor_id
        CHECK (sensor_id REGEXP '^[A-Z]{3,5}-[0-9]{6}$'),
    CONSTRAINT chk_telemetry_sensor_type
        CHECK (sensor_type IN ('TEMPERATURE','PRESSURE','VIBRATION','VOLTAGE'))
) ENGINE=InnoDB
)SQL";
    if (!connection_->execute(createTable)) {
        lastError_ = connection_->lastError();
        return false;
    }

    const std::string createAlertTable = R"SQL(
CREATE TABLE IF NOT EXISTS alerts (
    alert_id VARCHAR(64) NOT NULL,
    sensor_id VARCHAR(32) NOT NULL,
    timestamp VARCHAR(35) NOT NULL,
    sensor_type VARCHAR(16) NOT NULL,
    recorded_value DOUBLE NOT NULL,
    minimum_threshold DOUBLE NOT NULL,
    maximum_threshold DOUBLE NOT NULL,
    severity VARCHAR(16) NOT NULL,
    description TEXT NOT NULL,
    PRIMARY KEY (alert_id),
    INDEX idx_alert_sensor_id (sensor_id),
    INDEX idx_alert_timestamp (timestamp),
    INDEX idx_alert_severity (severity),
    CONSTRAINT chk_alert_sensor_id
        CHECK (sensor_id REGEXP '^[A-Z]{3,5}-[0-9]{6}$'),
    CONSTRAINT chk_alert_sensor_type
        CHECK (sensor_type IN ('TEMPERATURE','PRESSURE','VIBRATION','VOLTAGE')),
    CONSTRAINT chk_alert_severity
        CHECK (severity IN ('INFO','LOW','MEDIUM','HIGH','CRITICAL'))
) ENGINE=InnoDB
)SQL";
    if (!connection_->execute(createAlertTable)) {
        lastError_ = connection_->lastError();
        return false;
    }
    return true;
}

bool MySqlTelemetryRepository::store(const TelemetryRecord& record) {
    lastError_.clear();
    if (!record.isValid()) {
        lastError_ = "invalid telemetry record";
        return false;
    }

    static const char insertSql[] =
        "INSERT INTO telemetry "
        "(sensor_id, timestamp, sensor_type, value) "
        "VALUES (?, ?, ?, ?)";
    std::vector<MySqlParameter> parameters{
        MySqlParameter::string(record.sensorId()),
        MySqlParameter::string(record.timestamp()),
        MySqlParameter::string(record.sensorType()),
        MySqlParameter::number(record.value())};
    if (!connection_->executePrepared(insertSql, parameters)) {
        lastError_ = connection_->lastError();
        return false;
    }
    return true;
}

bool MySqlTelemetryRepository::storeAll(
    const std::vector<TelemetryRecord>& records) {
    if (!connection_->execute("START TRANSACTION")) {
        lastError_ = connection_->lastError();
        return false;
    }
    for (const TelemetryRecord& record : records) {
        if (!store(record)) {
            connection_->execute("ROLLBACK");
            return false;
        }
    }
    if (!connection_->execute("COMMIT")) {
        lastError_ = connection_->lastError();
        connection_->execute("ROLLBACK");
        return false;
    }
    return true;
}

bool MySqlTelemetryRepository::storeAlert(const Alert& alert) {
    lastError_.clear();
    if (!alert.isValid()) {
        lastError_ = "invalid alert";
        return false;
    }
    if (alert.sensorType().empty()) {
        lastError_ = "invalid alert sensor information";
        return false;
    }

    static const char insertSql[] =
        "INSERT INTO alerts "
        "(alert_id, sensor_id, timestamp, sensor_type, recorded_value, "
        "minimum_threshold, maximum_threshold, severity, description) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)";
    std::vector<MySqlParameter> parameters{
        MySqlParameter::string(alert.alertId()),
        MySqlParameter::string(alert.sensorId()),
        MySqlParameter::string(alert.timestamp()),
        MySqlParameter::string(alert.sensorType()),
        MySqlParameter::number(alert.recordedValue()),
        MySqlParameter::number(alert.minimumThreshold()),
        MySqlParameter::number(alert.maximumThreshold()),
        MySqlParameter::string(alert.severity()),
        MySqlParameter::string(alert.description())};
    if (!connection_->executePrepared(insertSql, parameters)) {
        lastError_ = connection_->lastError();
        return false;
    }
    return true;
}

bool MySqlTelemetryRepository::storeAllAlerts(
    const std::vector<Alert>& alerts) {
    if (!connection_->execute("START TRANSACTION")) {
        lastError_ = connection_->lastError();
        return false;
    }
    for (const Alert& alert : alerts) {
        if (!storeAlert(alert)) {
            connection_->execute("ROLLBACK");
            return false;
        }
    }
    if (!connection_->execute("COMMIT")) {
        lastError_ = connection_->lastError();
        connection_->execute("ROLLBACK");
        return false;
    }
    return true;
}

std::string MySqlTelemetryRepository::lastError() const {
    return lastError_;
}

} // namespace aerowatch
