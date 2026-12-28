# AeroWatch — Database Design Document

**Document ID:** AW-DBD-001  
**Version:** 1.0

## 1. Database Overview

AeroWatch shall use MySQL for local persistence.

The database shall store sensor configuration, telemetry history, and diagnostic alerts.

## 2. Database Tables

### Sensors

| **Field** | **Type** | **Constraint** |
|---|---|---|
| sensor_id | TEXT | PRIMARY KEY |
| sensor_type | TEXT | NOT NULL |
| min_threshold | REAL | NOT NULL |
| max_threshold | REAL | NOT NULL |
| enabled | INTEGER | NOT NULL |

### Telemetry

| **Field** | **Type** | **Constraint** |
|---|---|---|
| telemetry_id | INTEGER | PRIMARY KEY |
| sensor_id | TEXT | FOREIGN KEY |
| timestamp | TEXT | NOT NULL |
| sensor_type | TEXT | NOT NULL |
| value | REAL | NOT NULL |

### Alerts

| **Field** | **Type** | **Constraint** |
|---|---|---|
| alert_id | TEXT | PRIMARY KEY |
| sensor_id | TEXT | FOREIGN KEY |
| timestamp | TEXT | NOT NULL |
| sensor_type | TEXT | NOT NULL |
| recorded_value | REAL | NOT NULL |
| minimum_threshold | REAL | NOT NULL |
| maximum_threshold | REAL | NOT NULL |
| severity | TEXT | NOT NULL |
| description | TEXT | NOT NULL |

## 3. Relationships

- One sensor may produce many telemetry records.
- One sensor may generate many alerts.
- One telemetry record may generate zero or one initial anomaly alert.

## 4. Data Integrity

The database shall enforce:

- Primary key constraints.
- Foreign key constraints.
- Required field constraints.
- Valid sensor identifiers.
- Valid severity classifications.

## 5. Performance Considerations

Indexes shall be created on:

- Telemetry timestamps.
- Telemetry sensor identifiers.
- Alert timestamps.
- Alert severity.

## 6. Data Retention

The initial release shall retain all generated demonstration data until manually cleared.

## 7. Database Security

Database access shall use parameterized queries.

Database files shall be excluded from version control unless a sanitized demonstration database is intentionally included.