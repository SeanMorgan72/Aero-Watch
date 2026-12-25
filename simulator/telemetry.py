"""Telemetry record types and validation.

Purpose: define sensor types, immutable reading records, JSON conversion, and
validation for the Python telemetry simulator.
Role: supplies the shared data model used by generation and transmission.
Original author: Sean Morgan.
"""

from dataclasses import dataclass
from datetime import datetime
from enum import Enum
import math
import re
from typing import Mapping


class SensorType(str, Enum):
    TEMPERATURE = "TEMPERATURE"
    PRESSURE = "PRESSURE"
    VIBRATION = "VIBRATION"
    VOLTAGE = "VOLTAGE"


SENSOR_ID_PATTERN = re.compile(r"^[A-Z]{3,5}-\d{6}$")


@dataclass(frozen=True)
class SensorReading:
    sensor_id: str
    timestamp: str
    sensor_type: SensorType
    value: float

    def to_dict(self) -> dict:
        return {
            "sensor_id": self.sensor_id,
            "timestamp": self.timestamp,
            "sensor_type": self.sensor_type.value,
            "value": self.value,
        }

    @classmethod
    def from_dict(cls, record: Mapping) -> "SensorReading":
        if not isinstance(record, Mapping):
            raise ValueError("telemetry record must be a JSON object")

        required = {"sensor_id", "timestamp", "sensor_type", "value"}
        missing = required.difference(record)
        if missing:
            raise ValueError("missing required field(s): " + ", ".join(sorted(missing)))

        sensor_id = record["sensor_id"]
        if not isinstance(sensor_id, str) or not SENSOR_ID_PATTERN.fullmatch(sensor_id):
            raise ValueError("invalid sensor_id")

        timestamp = record["timestamp"]
        if not isinstance(timestamp, str):
            raise ValueError("invalid timestamp")
        try:
            parsed_timestamp = datetime.fromisoformat(
                timestamp[:-1] + "+00:00" if timestamp.endswith("Z") else timestamp
            )
            if parsed_timestamp.tzinfo is None:
                raise ValueError
        except ValueError as exc:
            raise ValueError("invalid timestamp") from exc

        try:
            sensor_type = SensorType(record["sensor_type"])
        except (TypeError, ValueError) as exc:
            raise ValueError("unknown sensor_type") from exc

        value = record["value"]
        if isinstance(value, bool) or not isinstance(value, (int, float)):
            raise ValueError("value must be a finite number")
        value = float(value)
        if not math.isfinite(value):
            raise ValueError("value must be a finite number")

        reading = cls(
            sensor_id=sensor_id,
            timestamp=timestamp,
            sensor_type=sensor_type,
            value=value,
        )
        validate_reading(reading)
        return reading


def validate_reading(reading: SensorReading) -> None:
    """Validate a record and enforce sensor-specific physical limits."""
    if not SENSOR_ID_PATTERN.fullmatch(reading.sensor_id):
        raise ValueError("invalid sensor_id")
    if not isinstance(reading.sensor_type, SensorType):
        raise ValueError("unknown sensor_type")
    if isinstance(reading.value, bool) or not isinstance(reading.value, (int, float)):
        raise ValueError("value must be a finite number")
    if not math.isfinite(reading.value):
        raise ValueError("value must be a finite number")

    try:
        parsed_timestamp = datetime.fromisoformat(
            reading.timestamp[:-1] + "+00:00"
            if reading.timestamp.endswith("Z")
            else reading.timestamp
        )
        if parsed_timestamp.tzinfo is None:
            raise ValueError("invalid timestamp")
    except (AttributeError, TypeError, ValueError) as exc:
        raise ValueError("invalid timestamp") from exc
