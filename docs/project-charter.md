# AeroWatch — Project Charter

**Project Name:** AeroWatch  
**Project Type:** Aerospace Telemetry Monitoring and Fault Detection Demonstrator  
**Project Version:** 1.0  
**Document Status:** Approved Baseline for Development  
**Project Classification:** Public Portfolio Demonstration — Unclassified

---

## 1. Project Purpose

AeroWatch is a software engineering demonstration designed to simulate the monitoring of aerospace system telemetry.

The application receives simulated sensor readings, validates incoming data, evaluates operating conditions, identifies abnormal readings, and produces diagnostic alerts.

The purpose is to demonstrate the development of reliable, modular software using engineering practices applicable to aerospace and defense software development.

## 2. Problem Statement

Complex aerospace systems generate large quantities of operational telemetry. Software must process this information accurately and identify potentially abnormal operating conditions.

AeroWatch addresses this general problem through a simulated telemetry monitoring environment.

## 3. Project Objectives

1. Develop a modular C++ telemetry processing application.
2. Create a Python-based telemetry simulation tool.
3. Implement configurable threshold-based anomaly detection.
4. Validate incoming sensor data.
5. Generate timestamped diagnostic alerts.
6. Store telemetry and alert records.
7. Implement automated unit and integration testing.
8. Establish automated build and test workflows.
9. Produce complete software engineering documentation.

## 4. Project Scope

### Included

- Simulated temperature, pressure, vibration, and voltage sensors.
- Telemetry ingestion.
- Data validation.
- Threshold monitoring.
- Fault classification.
- Diagnostic event logging.
- Historical data retrieval.
- Automated testing.
- Build automation.
- Software documentation.

### Excluded

- Real aircraft integration.
- Classified or controlled technical information.
- Weapons systems.
- Real-world flight control.
- Autonomous aircraft operation.
- Safety-critical certification claims.
- Connections to operational defense infrastructure.

## 5. Stakeholders

| Stakeholder | Responsibility |
|---|---|
| Project Developer | Design, implementation, testing |
| Software Reviewer | Review architecture and code quality |
| System Operator | Interact with monitoring application |
| Test Engineer | Verify requirements |
| Project Evaluator | Assess technical quality |

## 6. Success Criteria

The project is considered complete when:

- All mandatory software requirements are implemented.
- Valid telemetry is successfully processed.
- Invalid telemetry is rejected.
- Anomalies are correctly identified.
- Diagnostic alerts are generated.
- Historical records can be retrieved.
- Automated tests pass.
- The application builds in a documented Linux environment.
- The README provides reproducible installation and execution instructions.
- All requirements have corresponding verification evidence.

## 7. Deliverables

1. Executable software application.
2. Python telemetry simulator.
3. Automated test suite.
4. Engineering design documentation.
5. Requirements traceability matrix.
6. CI/CD configuration.
7. Demonstration dataset.
8. GitHub repository.
9. Project demonstration video.

## 8. Development Methodology

The project will use an iterative Agile-inspired development approach.

Work will be organized into short development iterations with defined objectives, implementation tasks, testing activities, and review milestones.

Every completed feature must be tested and documented before being considered complete.