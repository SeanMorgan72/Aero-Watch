
# AeroWatch Activity Diagram

## Purpose

This activity diagram illustrates the workflow of the AeroWatch telemetry monitoring application. It shows how the application loads its configuration, receives telemetry data, validates sensor readings, detects anomalies, generates alerts, and stores results.

## Activity Diagram

```mermaid
flowchart TD
    A([Start]) --> B[Load Configuration]
    B --> C{Configuration Valid?}

    C -- No --> D[Log Configuration Error]
    D --> E([Terminate Application])

    C -- Yes --> F[Initialize Application Components]
    F --> G[Receive Telemetry Record]
    G --> H[Validate Telemetry Record]

    H --> I{Telemetry Valid?}

    I -- No --> J[Log Invalid Telemetry Record]
    J --> K{More Records Available?}

    I -- Yes --> L[Retrieve Sensor Configuration]
    L --> M[Analyze Telemetry Reading]
    M --> N{Anomaly Detected?}

    N -- No --> O[Store Normal Telemetry Record]
    O --> P[Report Normal Status]

    N -- Yes --> Q[Generate Alert]
    Q --> R[Store Telemetry and Alert]
    R --> S[Report Anomaly Alert]

    P --> K
    S --> K

    K -- Yes --> G
    K -- No --> T[Close Database and Resources]
    T --> U([End])
```

## Workflow Explanation

1. **Start:** The application begins execution.
2. **Load Configuration:** AeroWatch loads its sensor thresholds and application settings.
3. **Validate Configuration:** The application checks whether the configuration is valid. If it is invalid, an error is logged and the application terminates.
4. **Initialize Components:** The application initializes the telemetry processor, validator, anomaly detector, and other required components.
5. **Receive Telemetry:** A telemetry record is received from the Python simulator.
6. **Validate Telemetry:** The application checks that the record contains valid sensor information and a usable reading.
7. **Handle Invalid Records:** Invalid records are logged and skipped.
8. **Analyze Reading:** Valid records are evaluated against the configured sensor thresholds.
9. **Determine Anomaly:** The application determines whether the reading is within its expected range.
10. **Store Normal Reading:** Normal telemetry records are saved to the database.
11. **Generate Alert:** If an anomaly is detected, AeroWatch generates an alert.
12. **Store Alert:** The telemetry record and corresponding alert are saved.
13. **Report Result:** The application reports either a normal reading or an anomaly alert.
14. **Check for More Records:** The application repeats the workflow while telemetry records remain.
15. **Shutdown:** When processing is complete, the application closes the database connection and releases resources.

## Engineering Notes

- Invalid telemetry records should not be processed by the anomaly detection engine.
- Sensor thresholds should be loaded from the configuration file rather than hardcoded.
- Both normal and abnormal telemetry records should be retained for later analysis.
- Anomaly alerts should include the sensor ID, timestamp, recorded value, and reason for the alert.
- The application should shut down cleanly when telemetry processing is complete.

**Implementation Status:** This diagram represents the planned application workflow. Update it as the implementation evolves.
