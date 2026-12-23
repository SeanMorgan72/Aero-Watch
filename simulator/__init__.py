"""AeroWatch telemetry simulator package."""

from .telemetry import SensorReading, SensorType, validate_reading
from .generator import TelemetryGenerator

__all__ = ["SensorReading", "SensorType", "TelemetryGenerator", "validate_reading"]
