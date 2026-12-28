#include "TelemetryRepository.h"

#include <mysql/mysql.h>

#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <regex>
#include <vector>
#include <array>
#include <cmath>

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

    bool queryPrepared(
        const std::string& sql,
        const std::vector<MySqlParameter>& parameters,
        std::vector<MySqlQueryRow>& rows) override {
        MYSQL_STMT* statement = mysql_stmt_init(mysql_);
        if (statement == nullptr) {
            lastError_ = "unable to allocate MySQL prepared statement";
            return false;
        }

        bool success = false;
        std::vector<MYSQL_BIND> parameterBinds(parameters.size());
        std::vector<unsigned long> parameterLengths(parameters.size());
        if (mysql_stmt_prepare(statement, sql.c_str(),
                               static_cast<unsigned long>(sql.size())) != 0) {
            lastError_ = mysql_stmt_error(statement);
            mysql_stmt_close(statement);
            return false;
        }

        for (std::size_t index = 0; index < parameters.size(); ++index) {
            MYSQL_BIND& bind = parameterBinds[index];
            std::memset(&bind, 0, sizeof(bind));
            if (parameters[index].type == MySqlParameter::Type::STRING) {
                bind.buffer_type = MYSQL_TYPE_STRING;
                bind.buffer =
                    const_cast<char*>(parameters[index].stringValue.c_str());
                parameterLengths[index] =
                    static_cast<unsigned long>(parameters[index].stringValue.size());
                bind.length = &parameterLengths[index];
                bind.buffer_length = parameterLengths[index];
            } else {
                bind.buffer_type = MYSQL_TYPE_DOUBLE;
                bind.buffer =
                    const_cast<double*>(&parameters[index].doubleValue);
            }
        }
        if (mysql_stmt_bind_param(statement, parameterBinds.data()) != 0
            || mysql_stmt_execute(statement) != 0) {
            lastError_ = mysql_stmt_error(statement);
            mysql_stmt_close(statement);
            return false;
        }

        MYSQL_RES* metadata = mysql_stmt_result_metadata(statement);
        if (metadata == nullptr) {
            lastError_ = mysql_stmt_error(statement);
            mysql_stmt_close(statement);
            return false;
        }

        const unsigned int columnCount = mysql_num_fields(metadata);
        std::vector<std::array<char, 1024>> buffers(columnCount);
        std::vector<unsigned long> lengths(columnCount);
        std::vector<MYSQL_BIND> resultBinds(columnCount);
        for (unsigned int index = 0; index < columnCount; ++index) {
            MYSQL_BIND& bind = resultBinds[index];
            std::memset(&bind, 0, sizeof(bind));
            bind.buffer_type = MYSQL_TYPE_STRING;
            bind.buffer = buffers[index].data();
            bind.buffer_length = static_cast<unsigned long>(buffers[index].size());
            bind.length = &lengths[index];
        }
        if (mysql_stmt_bind_result(statement, resultBinds.data()) != 0) {
            lastError_ = mysql_stmt_error(statement);
            mysql_free_result(metadata);
            mysql_stmt_close(statement);
            return false;
        }
        if (mysql_stmt_store_result(statement) != 0) {
            lastError_ = mysql_stmt_error(statement);
            mysql_free_result(metadata);
            mysql_stmt_close(statement);
            return false;
        }

        while (true) {
            const int fetch = mysql_stmt_fetch(statement);
            if (fetch == MYSQL_NO_DATA) {
                success = true;
                break;
            }
            if (fetch == MYSQL_DATA_TRUNCATED || fetch != 0) {
                lastError_ = mysql_stmt_error(statement);
                break;
            }
            MySqlQueryRow row;
            row.columns.reserve(columnCount);
            for (unsigned int index = 0; index < columnCount; ++index) {
                row.columns.emplace_back(
                    buffers[index].data(),
                    std::min<unsigned long>(lengths[index],
                                            static_cast<unsigned long>(buffers[index].size())));
            }
            rows.push_back(std::move(row));
        }

        mysql_free_result(metadata);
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

bool MySqlTelemetryRepository::retrieveTelemetryBySensorId(
    const std::string& sensorId,
    std::vector<TelemetryRecord>& records) {
    lastError_.clear();
    records.clear();
    static const std::regex sensorIdPattern(R"(^[A-Z]{3,5}-[0-9]{6}$)");
    if (!std::regex_match(sensorId, sensorIdPattern)) {
        lastError_ = "invalid sensor_id";
        return false;
    }

    static const char querySql[] =
        "SELECT sensor_id, timestamp, sensor_type, value "
        "FROM telemetry WHERE sensor_id = ? "
        "ORDER BY timestamp ASC, telemetry_id ASC";
    std::vector<MySqlQueryRow> rows;
    if (!connection_->queryPrepared(
            querySql, {MySqlParameter::string(sensorId)}, rows)) {
        lastError_ = connection_->lastError().empty()
            ? "database query failed" : connection_->lastError();
        return false;
    }

    for (const MySqlQueryRow& row : rows) {
        if (row.columns.size() != 4) {
            lastError_ = "invalid telemetry query result";
            records.clear();
            return false;
        }
        try {
            std::size_t consumed = 0;
            const double value = std::stod(row.columns[3], &consumed);
            if (consumed != row.columns[3].size() || !std::isfinite(value)) {
                throw std::invalid_argument("invalid value");
            }
            TelemetryRecord record(row.columns[0], row.columns[1],
                                   row.columns[2], value);
            if (!record.isValid()) {
                throw std::invalid_argument("invalid record");
            }
            records.push_back(std::move(record));
        } catch (const std::exception&) {
            lastError_ = "invalid telemetry query result";
            records.clear();
            return false;
        }
    }
    return true;
}

bool MySqlTelemetryRepository::retrieveAllAlerts(
    std::vector<Alert>& alerts) {
    lastError_.clear();
    alerts.clear();

    static const char querySql[] =
        "SELECT alert_id, sensor_id, timestamp, sensor_type, recorded_value, "
        "minimum_threshold, maximum_threshold, severity, description "
        "FROM alerts ORDER BY timestamp ASC, alert_id ASC";
    std::vector<MySqlQueryRow> rows;
    if (!connection_->queryPrepared(querySql, {}, rows)) {
        lastError_ = connection_->lastError().empty()
            ? "database query failed" : connection_->lastError();
        return false;
    }
    for (const MySqlQueryRow& row : rows) {
        if (row.columns.size() != 9) {
            lastError_ = "invalid alert query result";
            alerts.clear();
            return false;
        }
        try {
            auto number = [](const std::string& text) {
                std::size_t consumed = 0;
                const double value = std::stod(text, &consumed);
                if (consumed != text.size() || !std::isfinite(value)) {
                    throw std::invalid_argument("invalid number");
                }
                return value;
            };
            Alert alert(row.columns[0], row.columns[1], row.columns[2],
                        row.columns[3], number(row.columns[4]),
                        number(row.columns[5]), number(row.columns[6]),
                        row.columns[7], row.columns[8]);
            if (!alert.isValid()) {
                throw std::invalid_argument("invalid alert");
            }
            alerts.push_back(std::move(alert));
        } catch (const std::exception&) {
            lastError_ = "invalid alert query result";
            alerts.clear();
            return false;
        }
    }
    return true;
}

bool MySqlTelemetryRepository::retrieveAlertsBySensorId(
    const std::string& sensorId,
    std::vector<Alert>& alerts) {
    lastError_.clear();
    alerts.clear();
    static const std::regex sensorIdPattern(R"(^[A-Z]{3,5}-[0-9]{6}$)");
    if (!std::regex_match(sensorId, sensorIdPattern)) {
        lastError_ = "invalid sensor_id";
        return false;
    }

    static const char querySql[] =
        "SELECT alert_id, sensor_id, timestamp, sensor_type, recorded_value, "
        "minimum_threshold, maximum_threshold, severity, description "
        "FROM alerts WHERE sensor_id = ? "
        "ORDER BY timestamp ASC, alert_id ASC";
    std::vector<MySqlQueryRow> rows;
    if (!connection_->queryPrepared(
            querySql, {MySqlParameter::string(sensorId)}, rows)) {
        lastError_ = connection_->lastError().empty()
            ? "database query failed" : connection_->lastError();
        return false;
    }

    std::vector<Alert> all;
    if (rows.empty()) {
        return true;
    }
    MySqlQueryRow dummy;
    (void)dummy;
    for (const MySqlQueryRow& row : rows) {
        if (row.columns.size() != 9) {
            lastError_ = "invalid alert query result";
            return false;
        }
        try {
            std::size_t recordedConsumed = 0;
            std::size_t minimumConsumed = 0;
            std::size_t maximumConsumed = 0;
            const double recorded = std::stod(row.columns[4], &recordedConsumed);
            const double minimum = std::stod(row.columns[5], &minimumConsumed);
            const double maximum = std::stod(row.columns[6], &maximumConsumed);
            if (recordedConsumed != row.columns[4].size()
                || minimumConsumed != row.columns[5].size()
                || maximumConsumed != row.columns[6].size()
                || !std::isfinite(recorded) || !std::isfinite(minimum)
                || !std::isfinite(maximum)) {
                throw std::invalid_argument("invalid number");
            }
            Alert alert(row.columns[0], row.columns[1], row.columns[2],
                        row.columns[3], recorded, minimum, maximum,
                        row.columns[7], row.columns[8]);
            if (!alert.isValid()) {
                throw std::invalid_argument("invalid alert");
            }
            all.push_back(std::move(alert));
        } catch (const std::exception&) {
            lastError_ = "invalid alert query result";
            return false;
        }
    }
    alerts.swap(all);
    return true;
}

bool MySqlTelemetryRepository::getTelemetryBySensorId(
    const std::string& sensorId,
    std::vector<TelemetryRecord>& records) {
    return retrieveTelemetryBySensorId(sensorId, records);
}

bool MySqlTelemetryRepository::getHistoricalAlerts(
    std::vector<Alert>& alerts) {
    return retrieveAllAlerts(alerts);
}

std::string MySqlTelemetryRepository::lastError() const {
    return lastError_;
}

} // namespace aerowatch
