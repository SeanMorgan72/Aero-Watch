
# AeroWatch — Software Design Description

**Document ID:** AW-SDD-001  
**Version:** 1.0

---

## 1. Purpose

This document describes the internal software organization, classes, interfaces, and processing logic used by AeroWatch.

## 2. Programming Paradigm

The application shall use object-oriented programming principles.

The design shall demonstrate:

- Encapsulation.
- Abstraction.
- Inheritance where appropriate.
- Polymorphism where appropriate.
- Composition.
- Dependency injection or explicit dependency passing.

## 3. Proposed Class Structure

### 3.1 TelemetryRecord

Represents an individual sensor reading.

**Attributes:**

- `sensorId`
- `timestamp`
- `sensorType`
- `value`

**Responsibilities:**

- Store telemetry information.
- Provide read-only access to record attributes.

### 3.2 Sensor

Represents a simulated sensor.

**Attributes:**

- `sensorId`
- `sensorType`
- `minimumThreshold`
- `maximumThreshold`

**Responsibilities:**

- Identify sensor configuration.
- Define expected operating limits.

### 3.3 TelemetryValidator

**Responsibilities:**

- Validate telemetry records.
- Identify missing information.
- Reject malformed records.

### 3.4 TelemetryProcessor

**Responsibilities:**

- Coordinate telemetry processing.
- Send validated records to downstream components.

### 3.5 AnomalyDetector

**Responsibilities:**

- Evaluate readings against thresholds.
- Determine anomaly severity.
- Return diagnostic results.

### 3.6 Alert

Represents an anomaly event.

**Attributes:**

- `alertId`
- `sensorId`
- `timestamp`
- `severity`
- `description`

### 3.7 AlertManager

**Responsibilities:**

- Generate alerts.
- Manage alert records.
- Provide alert retrieval functionality.

### 3.8 TelemetryRepository

**Responsibilities:**

- Save telemetry records.
- Retrieve historical records.
- Save alert records.

### 3.9 ConfigurationManager

**Responsibilities:**

- Load configuration.
- Validate thresholds.
- Provide sensor configuration.

## 4. Processing Algorithm

```text
FUNCTION processTelemetry(record):

    IF record is invalid:

        log validation failure

        return REJECTED


    sensor = retrieveSensorConfiguration(record.sensorId)


    IF sensor does not exist:

        log unknown sensor

        return REJECTED


    result = anomalyDetector.evaluate(

        record.value,

        sensor.minimumThreshold,

        sensor.maximumThreshold

    )


    saveTelemetry(record)


    IF result indicates anomaly:

        alert = createAlert(record, result)

        saveAlert(alert)

        publishAlert(alert)


    return PROCESSED
```

## 5. Anomaly Detection Logic

For each sensor:

- Values inside the configured range are classified as `NORMAL`.
- Values outside the configured range are classified as `ANOMALOUS`.
- Severity is assigned using configurable deviation rules.

The initial implementation shall use deterministic threshold-based detection.

Machine learning is intentionally excluded from the first release to keep behavior explainable and testable.

## 6. Error Handling Strategy

Use explicit error results for expected failures.

**Examples:**

- `InvalidTelemetry`
- `UnknownSensor`
- `InvalidConfiguration`
- `DatabaseUnavailable`

Unexpected failures shall be handled at the application boundary and logged appropriately.

## 7. Logging

Log records shall include:

- Event timestamp.
- Event category.
- Severity.
- Component.
- Diagnostic message.

Logs shall not contain credentials or unnecessary sensitive information.

## 8. Coding Standards

- Use meaningful class and variable names.
- Use consistent formatting.
- Prefer const correctness.
- Avoid unnecessary global variables.
- Keep functions focused.
- Document public interfaces.
- Avoid duplicated logic.
- Use smart pointers when dynamic ownership is necessary.
- Avoid unsafe memory management patterns.

## 9. Memory Management

The application shall use modern C++ resource management practices, including RAII and standard library containers.

Raw pointers shall not be used for unnecessary ownership management.
