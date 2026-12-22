# AeroWatch — Software Test Plan

**Document ID:** AW-STP-001  
**Version:** 1.0

## 1. Purpose

This document defines the verification activities required to demonstrate that AeroWatch satisfies its software requirements.

## 2. Testing Objectives

- Verify functional requirements.
- Identify software defects.
- Validate component interfaces.
- Verify error handling.
- Evaluate performance.
- Confirm system stability.

## 3. Testing Levels

### 3.1 Unit Testing

Individual classes and functions shall be tested independently.

Examples:

- TelemetryValidator tests.
- AnomalyDetector tests.
- ConfigurationManager tests.
- AlertManager tests.

### 3.2 Integration Testing

Integration tests shall verify communication between:

- Telemetry input and validation.
- Validation and processing.
- Processing and anomaly detection.
- Alert management and persistence.

### 3.3 System Testing

The complete application shall be tested using simulated telemetry scenarios.

### 3.4 Regression Testing

Previously passed tests shall be executed after software modifications.

### 3.5 Performance Testing

The application shall be evaluated using a repeatable dataset containing at least 100,000 simulated telemetry records.

The 1,000-records-per-second target shall be measured and documented.

## 4. Test Environment

| **Component**      | **Environment** |
|--------------------|-----------------|
| Operating System   | Ubuntu Linux    |
| Compiler           | GCC             |
| Language           | C++17           |
| Test Framework     | GoogleTest      |
| Database           | MySQL           |
| Build System       | CMake           |
| Automation         | GitHub Actions  |

## 5. Test Cases

| **Test ID** | **Test Description**          | **Expected Result**              |
|-------------|-------------------------------|----------------------------------|
| TC-001      | Submit valid telemetry        | Accepted                         |
| TC-002      | Submit missing sensor ID      | Rejected                         |
| TC-003      | Submit invalid timestamp      | Rejected                         |
| TC-004      | Submit unknown sensor         | Rejected                         |
| TC-005      | Submit normal temperature     | No alert                         |
| TC-006      | Submit excessive temperature  | Alert generated                  |
| TC-007      | Submit excessive vibration    | Alert generated                  |
| TC-008      | Submit non-finite value       | Rejected                         |
| TC-009      | Submit multiple records       | All valid records processed      |
| TC-010      | Database unavailable          | Error handled                    |
| TC-011      | Invalid configuration         | Startup failure with diagnostic  |
| TC-012      | Retrieve historical telemetry | Correct records returned         |
| TC-013      | Restart application           | Stored records remain available  |
| TC-014      | Process 100,000 records       | Performance results recorded     |

## 6. Acceptance Criteria

- All mandatory functional test cases pass.
- No unresolved critical defects remain.
- Invalid input is handled appropriately.
- Database operations preserve data integrity.
- Automated tests execute successfully in CI.
- Performance results are recorded with test environment details.

## 7. Test Reporting

Every test execution shall record:

- Test identifier.
- Test description.
- Execution date.
- Test result.
- Software version.
- Defect reference, when applicable.

## 8. Defect Classification

| **Severity** | **Description**                                             |
|--------------|-------------------------------------------------------------|
| Critical     | Application cannot perform core processing                  |
| High         | Major functionality fails                                   |
| Medium       | Functionality works incorrectly under specific conditions   |
| Low          | Minor issue with limited impact                             |

## 9. Test Completion

Testing shall be considered complete when all required verification activities have been executed and results have been documented.