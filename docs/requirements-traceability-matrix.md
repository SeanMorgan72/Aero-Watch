# AeroWatch — Requirements Traceability Matrix

**Document ID:** AW-RTM-001  
**Version:** 1.0

## 1. Purpose

This document establishes traceability between software requirements, implementation components, and verification activities.

## 2. Traceability Matrix

| **Requirement** | **Software Component** | **Test Case** |
| --------------- | ---------------------- | ------------- |
| FR-001          | TelemetryInput         | TC-001        |
| FR-002          | TelemetryRecord        | TC-001        |
| FR-003          | TelemetryValidator     | TC-003        |
| FR-004          | TelemetryValidator     | TC-002, TC-008 |
| FR-005          | Sensor                 | TC-001        |
| FR-006          | AnomalyDetector        | TC-005        |
| FR-007          | AnomalyDetector        | TC-006, TC-007 |
| FR-008          | AlertManager           | TC-006        |
| FR-009          | AlertManager           | TC-006        |
| FR-010          | EventLogger            | TC-002        |
| FR-011          | TelemetryRepository    | TC-012        |
| FR-012          | ConfigurationManager   | TC-011        |
| FR-013          | SystemMonitor          | System test   |
| FR-014          | ErrorHandler           | TC-010        |

## 3. Traceability Rules

1. Every functional requirement shall have an implementation component.
2. Every functional requirement shall have at least one verification method.
3. Every test case shall reference one or more requirements.
4. Changes to requirements shall trigger a traceability review.
5. Unimplemented requirements shall remain identified as open.

## 4. Verification Status

Initial status for all requirements: **NOT VERIFIED**.

Requirements shall only be marked VERIFIED after successful execution of their associated tests.

## 5. Completion Criteria

All mandatory requirements must be implemented, tested, and linked to documented verification evidence before the project release.