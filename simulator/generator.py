"""Realistic sensor telemetry generation.

Purpose: generate reproducible normal, abnormal, and mixed sensor readings.
Role: core scenario engine for the Python simulator and CLI, with configurable
sensor types, thresholds, anomaly probability, timing, and random seeds.
Original author: Sean Morgan.
"""

from datetime import datetime, timedelta, timezone
import math
import random
from typing import Iterable, Mapping, Optional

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
        anomaly_rate: float = 0.15,
        thresholds: Optional[Mapping[object, object]] = None,
    ) -> None:
        if scenario not in {"normal", "abnormal", "mixed"}:
            raise ValueError("scenario must be normal, abnormal, or mixed")
        if isinstance(anomaly_rate, bool) or not isinstance(anomaly_rate, (int, float)):
            raise ValueError("anomaly_rate must be between 0.0 and 1.0")
        anomaly_rate = float(anomaly_rate)
        if not 0.0 <= anomaly_rate <= 1.0:
            raise ValueError("anomaly_rate must be between 0.0 and 1.0")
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
        self.anomaly_rate = anomaly_rate
        self._sequence = 0
        self.thresholds = dict(SENSOR_CONFIG)
        if thresholds is not None:
            if not isinstance(thresholds, Mapping):
                raise ValueError("thresholds must be a mapping")
            for sensor_key, configured in thresholds.items():
                sensor_type = (
                    sensor_key
                    if isinstance(sensor_key, SensorType)
                    else SensorType(str(sensor_key).upper())
                )
                if sensor_type not in tuple(SensorType):
                    raise ValueError("invalid sensor type in thresholds")
                if not isinstance(configured, (tuple, list, Mapping)):
                    raise ValueError("threshold must contain low and high values")
                if isinstance(configured, Mapping):
                    low_key = next(
                        (key for key in ("low", "min", "minimum") if key in configured),
                        None,
                    )
                    high_key = next(
                        (key for key in ("high", "max", "maximum") if key in configured),
                        None,
                    )
                    if low_key is None or high_key is None:
                        raise ValueError("threshold must contain low/min and high/max values")
                    low = configured[low_key]
                    high = configured[high_key]
                else:
                    if len(configured) != 2:
                        raise ValueError("threshold must contain low and high values")
                    low, high = configured
                if isinstance(low, bool) or isinstance(high, bool):
                    raise ValueError("threshold values must be finite numbers")
                try:
                    low = float(low)
                    high = float(high)
                except (TypeError, ValueError) as exc:
                    raise ValueError("threshold values must be finite numbers") from exc
                if not math.isfinite(low) or not math.isfinite(high):
                    raise ValueError("threshold values must be finite numbers")
                if not (low < high):
                    raise ValueError("threshold low must be less than threshold high")
                prefix, _, _, noise = SENSOR_CONFIG[sensor_type]
                self.thresholds[sensor_type] = (prefix, low, high, noise)

    def generate(self, timestamp: Optional[datetime] = None) -> SensorReading:
        sensor_type = self.sensor_types[self._sequence % len(self.sensor_types)]
        self._sequence += 1

        prefix, low, high, noise = self.thresholds[sensor_type]
        sensor_id = f"{prefix}-{self._sequence:06d}"
        if timestamp is None:
            timestamp = datetime.now(timezone.utc)
        if timestamp.tzinfo is None:
            timestamp = timestamp.replace(tzinfo=timezone.utc)

        scenario = self.scenario
        if scenario == "mixed":
            scenario = "abnormal" if self._random.random() < self.anomaly_rate else "normal"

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
        if scenario == "normal":
            value = max(low, min(high, value))
        else:
            margin = max((high - low) * 0.01, 0.001)
            if value <= low:
                value = min(value, low - margin)
            else:
                value = max(value, high + margin)
        timestamp_text = timestamp.astimezone(timezone.utc).isoformat(
            timespec="milliseconds"
        ).replace("+00:00", "Z")
        value = round(value, 3)
        if scenario == "normal":
            value = max(low, min(high, value))
        elif value >= low and value <= high:
            value = low - margin if value - low <= high - value else high + margin
            value = round(value, 3)
        return SensorReading(sensor_id, timestamp_text, sensor_type, value)


def generate_stream(
    count: int,
    interval_seconds: float = 1.0,
    seed: Optional[int] = None,
    sensor_types: Optional[Iterable[SensorType]] = None,
    scenario: str = "mixed",
    anomaly_rate: float = 0.15,
    thresholds: Optional[Mapping[object, object]] = None,
) -> Iterable[SensorReading]:
    if isinstance(count, bool) or not isinstance(count, int) or count < 1:
        raise ValueError("count must be a positive integer")
    if isinstance(interval_seconds, bool) or interval_seconds < 0:
        raise ValueError("interval_seconds must be non-negative")

    generator = TelemetryGenerator(
        seed,
        sensor_types,
        scenario,
        anomaly_rate,
        thresholds,
    )
    start = datetime.now(timezone.utc)
    for index in range(count):
        yield generator.generate(start + timedelta(seconds=index * interval_seconds))
