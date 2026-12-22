
# AeroWatch Sequence Diagram

## 1. Purpose

The Sequence Diagram illustrates how the
AeroWatch components communicate during
telemetry processing.

## 2. Sequence Diagram

```mermaid
sequenceDiagram

    autonumber

    participant SIM as Python Simulator
    participant VAL as Validator
    participant PROC as Processor
    participant DET as Anomaly Detector
    participant ALERT as Alert Manager
    participant DB as Database
    participant CLI as Command Line

    SIM->>VAL: Send telemetry record

    VAL->>VAL: Validate input

    alt Invalid telemetry
        VAL-->>CLI: Report validation failure

    else Valid telemetry

        VAL->>PROC: Send validated record

        PROC->>DET: Evaluate sensor reading

        alt Normal reading
            DET-->>PROC: Return NORMAL
            PROC->>DB: Store telemetry
            DB-->>PROC: Confirm storage

        else Abnormal reading
            DET-->>PROC: Return anomaly
            PROC->>ALERT: Generate alert
            ALERT->>DB: Store alert
            DB-->>ALERT: Confirm storage
            ALERT->>CLI: Display diagnostic alert
        end
    end

```

## 3. Design Explanation

This diagram describes the order of
interactions during telemetry processing.

It demonstrates input validation,
anomaly detection, alert generation,
and database communication.

Invalid records are rejected before
they enter the processing pipeline.
