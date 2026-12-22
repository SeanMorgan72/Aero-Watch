# AeroWatch — Interface Control Document

**Document ID:** AW-ICD-001  
**Version:** 1.0

## 1. Purpose

This document defines the data interfaces between AeroWatch software components.

## 2. Telemetry Input Format

The Python simulator shall produce JSON telemetry records.

### Example Telemetry Record

```json
{
  "sensor_id": "TEMP-001",
  "timestamp": "2026-12-18T12:00:00Z",
  "sensor_type": "TEMPERATURE",
  "value": 74.5
}