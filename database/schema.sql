CREATE DATABASE IF NOT EXISTS aerowatch
    CHARACTER SET utf8mb4
    COLLATE utf8mb4_unicode_ci;

USE aerowatch;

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
) ENGINE=InnoDB;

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
) ENGINE=InnoDB;
