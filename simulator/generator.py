"""Realistic sensor telemetry generation."""

from datetime import datetime, timedelta, timezone
import random
from typing import Iterable, Optional

from .telemetry import SensorReading, SensorType


SENSOR_CONFIG = {
    SensorType.TEMPERATURE: ("TEMP", 20.0, 30.0, 0.6),
    SensorType.PRESSURE: ("PRES", 980.0, 1020.0, 2.5),
    SensorType.VIBRATION: ("VIB", 0.2, 4.0, 0.25),
    SensorType.VOLTAGE: ("VOLT", 11.8, 14.2, 0.08),
}


class TelemetryGenerator:
    def __init__(
        self,
        seed: Optional[int] = None,
        sensor_types: Optional[Iterable[SensorType]] = None,
        scenario: str = "mixed",
    ) -> None:
        if scenario not in {"normal", "abnormal", "mixed"}:
            raise ValueError("scenario must be normal, abnormal, or mixed")
        selected = tuple(sensor_types or tuple(SensorType))
        if not selected:
            raise ValueError("at least one sensor type is required")
        if len(set(selected)) != len(selected):
            raise ValueError("sensor types must be unique")
        for sensor_type in selected:
            if not isinstance(sensor_type, SensorType):
                raise ValueError("invalid sensor type")

        self._random = random.Random(seed)
        self.sensor_types = selected
        self.scenario = scenario
        self._sequence = 0

    def generate(self, timestamp: Optional[datetime] = None) -> SensorReading:
        sensor_type = self.sensor_types[self._sequence % len(self.sensor_types)]
        self._sequence += 1

        prefix, low, high, noise = SENSOR_CONFIG[sensor_type]
        sensor_id = f"{prefix}-{self._sequence:06d}"
        if timestamp is None:
            timestamp = datetime.now(timezone.utc)
        if timestamp.tzinfo is None:
            timestamp = timestamp.replace(tzinfo=timezone.utc)

        scenario = self.scenario
        if scenario == "mixed":
            scenario = "abnormal" if self._random.random() < 0.15 else "normal"

        if scenario == "normal":
            midpoint = (low + high) / 2.0
            value = midpoint + self._random.gauss(0.0, (high - low) * 0.12)
            value = max(low, min(high, value))
        else:
            if sensor_type == SensorType.VIBRATION:
                value = self._random.uniform(high * 1.25, high * 2.0)
            else:
                span = high - low
                if self._random.random() < 0.5:
                    value = self._random.uniform(low - span * 0.25, low - span * 0.05)
                else:
                    value = self._random.uniform(high + span * 0.05, high + span * 0.25)

        value += self._random.gauss(0.0, noise)
        timestamp_text = timestamp.astimezone(timezone.utc).isoformat(
            timespec="milliseconds"
        ).replace("+00:00", "Z")
        return SensorReading(sensor_id, timestamp_text, sensor_type, round(value, 3))


def generate_stream(
    count: int,
    interval_seconds: float = 1.0,
    seed: Optional[int] = None,
    sensor_types: Optional[Iterable[SensorType]] = None,
    scenario: str = "mixed",
) -> Iterable[SensorReading]:
    if isinstance(count, bool) or not isinstance(count, int) or count < 1:
        raise ValueError("count must be a positive integer")
    if isinstance(interval_seconds, bool) or interval_seconds < 0:
        raise ValueError("interval_seconds must be non-negative")

    generator = TelemetryGenerator(seed, sensor_types, scenario)
    start = datetime.now(timezone.utc)
    for index in range(count):
        yield generator.generate(start + timedelta(seconds=index * interval_seconds))
