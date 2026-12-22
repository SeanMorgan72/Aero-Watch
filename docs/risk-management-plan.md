# AeroWatch — Risk Management Plan

**Document ID:** AW-RMP-001  
**Version:** 1.0

## 1. Purpose

Identify project risks, assess potential impacts, and establish mitigation strategies.

## 2. Risk Assessment

Probability and impact are scored from 1 to 5.

**Risk Score = Probability × Impact.**

| **Risk**                        | **Probability** | **Impact** | **Score** |
|---------------------------------|-----------------|------------|-----------|
| Scope expansion                | 4               | 4          | 16        |
| Database integration problems  | 3               | 3          | 9         |
| Incorrect anomaly detection    | 3               | 5          | 15        |
| Build environment differences  | 3               | 3          | 9         |
| Insufficient test coverage     | 3               | 4          | 12        |
| Performance limitations        | 3               | 3          | 9         |
| Dependency vulnerabilities     | 2               | 4          | 8         |

## 3. Mitigation Strategies

### Scope Expansion

Keep the initial release limited to the defined requirements.

### Database Integration

Develop and test database operations independently before integration.

### Incorrect Anomaly Detection

Use deterministic threshold rules and test boundary conditions.

### Build Environment Differences

Use CMake and document compiler versions and dependencies.

### Insufficient Test Coverage

Map every functional requirement to a verification test.

### Performance Limitations

Establish a repeatable benchmark dataset and profile performance.

### Dependency Vulnerabilities

Use maintained dependencies and automated vulnerability scanning.

## 4. Risk Monitoring

Risks shall be reviewed at the end of each development iteration.

New risks shall be documented as they are identified.

## 5. Risk Closure

A risk may be closed when its cause has been eliminated, its impact has been mitigated, or it is no longer applicable.