"""Python tests for AeroWatch telemetry generation and transmission.

Purpose: verify scenario generation, validation, JSON Lines round trips, and
abnormal/normal behavior.
Role: unittest suite for the simulator package and CLI support components.
Original author: Sean Morgan.
"""

import io
import json
import sys
import unittest
from datetime import datetime, timezone

sys.path.insert(0, ".")

from simulator.generator import TelemetryGenerator, generate_stream
from simulator.telemetry import SensorReading, SensorType
from simulator.transmission import receive_json_lines, transmit_json_lines


class TelemetryGeneratorTests(unittest.TestCase):
    def test_anomaly_rate_zero_and_one_are_exact(self):
        normal = TelemetryGenerator(
            seed=42,
            sensor_types=[SensorType.TEMPERATURE],
            scenario="mixed",
            anomaly_rate=0.0,
        )
        normal_readings = [normal.generate() for _ in range(100)]
        self.assertTrue(all(20.0 <= reading.value <= 30.0 for reading in normal_readings))

        abnormal = TelemetryGenerator(
            seed=42,
            sensor_types=[SensorType.TEMPERATURE],
            scenario="mixed",
            anomaly_rate=1.0,
        )
        abnormal_readings = [abnormal.generate() for _ in range(100)]
        self.assertTrue(
            all(reading.value < 20.0 or reading.value > 30.0
                for reading in abnormal_readings)
        )

    def test_mixed_anomaly_rate_is_reflected_by_generated_readings(self):
        generator = TelemetryGenerator(
            seed=123,
            sensor_types=[SensorType.TEMPERATURE],
            scenario="mixed",
            anomaly_rate=0.25,
        )
        readings = [generator.generate() for _ in range(1000)]
        anomaly_count = sum(
            reading.value < 20.0 or reading.value > 30.0
            for reading in readings
        )
        self.assertGreater(anomaly_count, 200)
        self.assertLess(anomaly_count, 300)

    def test_custom_thresholds_apply_to_normal_and_abnormal_readings(self):
        thresholds = {SensorType.TEMPERATURE: (21.0, 29.0)}
        normal = TelemetryGenerator(
            seed=7,
            sensor_types=[SensorType.TEMPERATURE],
            scenario="normal",
            thresholds=thresholds,
        )
        for _ in range(50):
            reading = normal.generate()
            self.assertGreaterEqual(reading.value, 21.0)
            self.assertLessEqual(reading.value, 29.0)

        abnormal = TelemetryGenerator(
            seed=7,
            sensor_types=[SensorType.TEMPERATURE],
            scenario="abnormal",
            thresholds=thresholds,
        )
        for _ in range(50):
            reading = abnormal.generate()
            self.assertTrue(reading.value < 21.0 or reading.value > 29.0)

    def test_anomaly_rate_validation(self):
        for invalid in (-0.01, 1.01, "0.5", True):
            with self.assertRaisesRegex(ValueError, "anomaly_rate"):
                TelemetryGenerator(anomaly_rate=invalid)

    def test_threshold_validation_and_seed_reproducibility(self):
        with self.assertRaisesRegex(ValueError, "low must be less"):
            TelemetryGenerator(
                thresholds={SensorType.TEMPERATURE: (30.0, 20.0)}
            )

        first = TelemetryGenerator(seed=99, anomaly_rate=0.4)
        second = TelemetryGenerator(seed=99, anomaly_rate=0.4)
        timestamp = datetime(2026, 12, 23, tzinfo=timezone.utc)
        self.assertEqual(
            [first.generate(timestamp).to_dict() for _ in range(20)],
            [second.generate(timestamp).to_dict() for _ in range(20)],
        )
    def test_supported_sensor_types_generate_realistic_records(self):
        generator = TelemetryGenerator(
            seed=42,
            sensor_types=tuple(SensorType),
            scenario="normal",
        )
        timestamp = datetime(2026, 12, 23, tzinfo=timezone.utc)

        records = [generator.generate(timestamp) for _ in range(4)]

        self.assertEqual({record.sensor_type for record in records}, set(SensorType))
        self.assertEqual(len({record.sensor_id for record in records}), 4)
        for record in records:
            self.assertTrue(record.timestamp.endswith("Z"))
            self.assertTrue(isinstance(record.value, float))

    def test_normal_values_remain_in_operating_ranges(self):
        ranges = {
            SensorType.TEMPERATURE: (20.0, 30.0),
            SensorType.PRESSURE: (980.0, 1020.0),
            SensorType.VIBRATION: (0.0, 4.0),
            SensorType.VOLTAGE: (11.8, 14.2),
        }
        for sensor_type, (low, high) in ranges.items():
            generator = TelemetryGenerator(seed=7, sensor_types=[sensor_type], scenario="normal")
            for _ in range(20):
                reading = generator.generate()
                self.assertGreaterEqual(reading.value, low)
                self.assertLessEqual(reading.value, high)

    def test_stream_validates_count_and_interval(self):
        with self.assertRaisesRegex(ValueError, "positive integer"):
            list(generate_stream(0))
        with self.assertRaisesRegex(ValueError, "non-negative"):
            list(generate_stream(1, -1.0))

    def test_abnormal_values_are_outside_operating_ranges(self):
        ranges = {
            SensorType.TEMPERATURE: (20.0, 30.0),
            SensorType.PRESSURE: (980.0, 1020.0),
            SensorType.VIBRATION: (0.2, 4.0),
            SensorType.VOLTAGE: (11.8, 14.2),
        }
        for sensor_type, (low, high) in ranges.items():
            generator = TelemetryGenerator(seed=7, sensor_types=[sensor_type], scenario="abnormal")
            for _ in range(20):
                reading = generator.generate()
                self.assertTrue(reading.value < low or reading.value > high)


class TelemetryValidationTests(unittest.TestCase):
    def valid_record(self):
        return {
            "sensor_id": "TEMP-000001",
            "timestamp": "2026-12-23T12:00:00Z",
            "sensor_type": "TEMPERATURE",
            "value": 25.0,
        }

    def test_round_trip_json_lines(self):
        output = io.StringIO()
        record = SensorReading.from_dict(self.valid_record())
        self.assertEqual(transmit_json_lines([record], output), 1)

        received = list(receive_json_lines(io.StringIO(output.getvalue())))
        self.assertEqual(received, [record])

    def test_missing_field_rejected(self):
        record = self.valid_record()
        del record["value"]
        with self.assertRaisesRegex(ValueError, "missing required"):
            SensorReading.from_dict(record)

    def test_unknown_type_rejected(self):
        record = self.valid_record()
        record["sensor_type"] = "HUMIDITY"
        with self.assertRaisesRegex(ValueError, "unknown sensor_type"):
            SensorReading.from_dict(record)

    def test_nan_rejected(self):
        record = self.valid_record()
        record["value"] = float("nan")
        with self.assertRaisesRegex(ValueError, "finite number"):
            SensorReading.from_dict(record)

    def test_invalid_json_rejected(self):
        with self.assertRaisesRegex(ValueError, "invalid JSON"):
            list(receive_json_lines(io.StringIO("{bad json\n")))


if __name__ == "__main__":
    unittest.main()
