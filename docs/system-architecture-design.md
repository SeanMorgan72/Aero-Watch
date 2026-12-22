# AeroWatch --- System Architecture Design

**Document ID:** AW-SAD-001\
**Version:** 1.0

## 1. Architectural Overview

AeroWatch shall implement a modular, layered architecture.

The system shall separate telemetry generation, ingestion, validation,
processing, anomaly detection, alert management, and persistence.

Each component shall have a defined responsibility and communicate
through documented interfaces.

## 2. High-Level Architecture

The following diagram represents the high-level architecture and the
flow of telemetry through the system.

``` mermaid
flowchart TD
    A[Python Telemetry Simulator] --> B[Telemetry Input Interface]
    B --> C[Data Validation Module]

    C -->|Valid Records| D[Telemetry Processing Engine]
    C -->|Invalid Records| H[Diagnostic Reporting]

    D --> E[Anomaly Detection Engine]
    D --> G[Data Persistence]
    E --> F[Alert Management]
    F --> G
    F --> H

    G --> I[MySQL Database]
```

## 3. Component Responsibilities

### 3.1 Telemetry Simulator

Responsible for generating simulated sensor readings.

The simulator shall:

-   Generate realistic sample values.
-   Support normal operating conditions.
-   Support configurable abnormal conditions.
-   Produce timestamped JSON records.
-   Allow repeatable test scenarios using configurable random seeds.

### 3.2 Telemetry Input Interface

Responsible for receiving telemetry records and passing them to
validation.

### 3.3 Data Validation Module

Responsible for verifying:

-   Required fields.
-   Data types.
-   Timestamp format.
-   Sensor identifiers.
-   Numeric validity.
-   Configured value constraints.

### 3.4 Telemetry Processing Engine

Responsible for processing valid telemetry records and coordinating
downstream operations.

### 3.5 Anomaly Detection Engine

Responsible for evaluating telemetry against configurable thresholds.

### 3.6 Alert Management

Responsible for generating and managing diagnostic alerts.

### 3.7 Data Persistence

Responsible for storing telemetry and alerts in SQLite.

### 3.8 Diagnostic Reporting

Responsible for displaying processing status, alerts, and historical
records.

## 4. Architecture Principles

The system shall follow these principles:

1.  Separation of concerns.
2.  High cohesion.
3.  Low coupling.
4.  Explicit interfaces.
5.  Dependency management.
6.  Defensive input validation.
7.  Automated verification.
8.  Traceability between requirements and implementation.

## 5. Data Flow

1.  The simulator generates a telemetry record.
2.  The input interface receives the record.
3.  The validation module checks its structure and values.
4.  Invalid records are logged and rejected.
5.  Valid records enter the processing engine.
6.  The anomaly detector evaluates the readings.
7.  Alerts are generated when necessary.
8.  Telemetry and alerts are persisted.
9.  Diagnostic reporting displays the results.

## 6. Failure Handling

The system shall distinguish between:

-   Invalid input.
-   Configuration errors.
-   Database errors.
-   Processing errors.
-   Unexpected application failures.

Recoverable errors shall be logged without unnecessarily interrupting
the processing of unrelated records.

## 7. Architectural Constraints

No component shall depend directly on the internal implementation of
another component when a documented interface can be used.

The anomaly detection engine shall not directly manage database
operations.

------------------------------------------------------------------------

**Source consistency note:** The high-level architecture diagram on page
1 labels the database as **MySQL Database**, while Section 3.7 on page 2
specifies that Data Persistence stores telemetry and alerts in
**MySQL**. Both statements have been preserved from the source
document; the intended database technology should be clarified in a
future revision.
