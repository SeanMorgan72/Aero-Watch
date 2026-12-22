
# AeroWatch Class Diagram

## 1. Purpose

The Class Diagram illustrates the object-oriented
structure of the AeroWatch C++ application.

## 2. Class Diagram

```mermaid
classDiagram

    class TelemetryRecord {
        +string sensorId
        +string timestamp
        +string sensorType
        +double value
    }

    class SensorConfig {
        +string sensorId
        +string sensorType
        +double minimum
        +double maximum
    }

    class TelemetryValidator {
        +bool isValid(record, reason)
    }

    class TelemetryProcessor {
        -TelemetryValidator validator
        -AnomalyDetector detector
        +process(record)
    }

    class AnomalyDetector {
        +evaluate(value, config)
        +toString(status)
    }

    class AlertManager {
        +createAlert(record, status)
        +publishAlert(alert)
    }

    class Alert {
        +string alertId
        +string sensorId
        +string timestamp
        +string severity
        +string description
        +double recordedValue
    }

    class TelemetryRepository {
        +saveTelemetry(record)
        +saveAlert(alert)
        +getTelemetry(sensorId)
        +getAlerts()
    }

    TelemetryProcessor --> TelemetryValidator
    TelemetryProcessor --> AnomalyDetector
    TelemetryProcessor --> AlertManager
    TelemetryProcessor --> TelemetryRepository

    AnomalyDetector --> SensorConfig
    AlertManager --> Alert
    TelemetryRepository --> TelemetryRecord
    TelemetryRepository --> Alert

```

## 3. Design Explanation

TelemetryRecord represents an individual
sensor measurement.

SensorConfig stores sensor operating limits.

TelemetryValidator checks incoming records.

AnomalyDetector evaluates sensor readings.

TelemetryProcessor coordinates processing.

AlertManager creates diagnostic alerts.

TelemetryRepository manages persistent data.
```

## 4. Write the Activity Diagram

Open `activity-diagram.md`.

<CodeBlock language="markdown" editable>
# AeroWatch Activity Diagram

## 1. Purpose

The Activity Diagram illustrates the workflow
of the AeroWatch application from startup
through telemetry processing and shutdown.

## 2. Activity Diagram

```mermaid
flowchart TD

    START(["Start Application"])

    CONFIG["Load Sensor Configuration"]

    CHECK{"Configuration Valid?"}

    INIT["Initialize Components"]

    INPUT["Receive Telemetry"]

    VALIDATE["Validate Telemetry"]

    VALID{"Telemetry Valid?"}

    SENSOR["Retrieve Sensor Configuration"]

    DETECT["Evaluate Sensor Reading"]

    NORMAL{"Reading Within Thresholds?"}

    SAVE["Save Telemetry"]

    ALERT["Generate Diagnostic Alert"]

    STORE["Store Alert"]

    REPORT["Display Processing Results"]

    MORE{"More Records?"}

    END(["Shutdown Application"])

    START --> CONFIG

    CONFIG --> CHECK

    CHECK -->|No| END

    CHECK -->|Yes| INIT

    INIT --> INPUT

    INPUT --> VALIDATE

    VALIDATE --> VALID

    VALID -->|No| REPORT

    VALID -->|Yes| SENSOR

    SENSOR --> DETECT

    DETECT --> NORMAL

    NORMAL -->|Yes| SAVE

    NORMAL -->|No| ALERT

    ALERT --> STORE

    SAVE --> REPORT

    STORE --> REPORT

    REPORT --> MORE

    MORE -->|Yes| INPUT

    MORE -->|No| END

```

## 3. Design Explanation

The application begins by loading its
sensor configuration.

Incoming telemetry is validated before
being evaluated.

Normal readings are stored as telemetry.

Abnormal readings generate diagnostic alerts.

Processing continues until no more records
are available.
