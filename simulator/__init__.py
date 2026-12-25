"""AeroWatch telemetry simulator package.

Purpose: expose the public telemetry model and generator interfaces.
Role: package entry point shared by the CLI and test suite.
Original author: Sean Morgan.
"""

from .telemetry import SensorReading, SensorType, validate_reading
from .generator import TelemetryGenerator

__all__ = ["SensorReading", "SensorType", "TelemetryGenerator", "validate_reading"]
