
# AeroWatch Component Diagram

## 1. Purpose

The Component Diagram illustrates the high-level
software architecture of AeroWatch.

It identifies the major software components and
their communication relationships.

## 2. Components

- Python Telemetry Simulator
- Telemetry Input Interface
- Telemetry Validator
- Telemetry Processor
- Anomaly Detection Engine
- Alert Manager
- Telemetry Repository
- MySQL Database
- Command-Line Interface

## 3. Component Diagram

```mermaid
flowchart TB

    subgraph SIM["Simulation Layer"]
        PY["Python Simulator"]
        JSON["JSON Telemetry Output"]
        PY --> JSON
    end

    subgraph APP["C++ Application"]
        INPUT["Telemetry Input"]
        VALID["Telemetry Validator"]
        PROC["Telemetry Processor"]
        DETECT["Anomaly Detector"]
        ALERT["Alert Manager"]

        INPUT --> VALID
        VALID --> PROC
        PROC --> DETECT
        DETECT --> ALERT
    end

    subgraph DATA["Data Layer"]
        REPO["Telemetry Repository"]
        DB[("SQLite Database")]
        REPO --> DB
    end

    subgraph UI["Reporting Layer"]
        CLI["Command-Line Interface"]
    end

    JSON --> INPUT
    PROC --> REPO
    ALERT --> REPO
    ALERT --> CLI

```

## 4. Design Explanation

The Python simulator generates synthetic
telemetry records.

The C++ application receives and validates
the records before processing them.

The anomaly detector evaluates sensor values
against configured operating thresholds.

The alert manager generates diagnostic alerts
when abnormal readings are detected.

The repository stores telemetry and alerts
in the MySQL database.
