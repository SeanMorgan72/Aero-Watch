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
