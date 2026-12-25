#include "AnomalyDetector.h"

/**
 * @file AnomalyDetectorTests.cpp
 * @brief Tests threshold classification and anomaly-detector error handling.
 *
 * Covers low, normal, and high readings, per-sensor configuration, boundary
 * values, unknown sensors, and non-finite values. These tests verify the C++
 * anomaly-detection subsystem.
 * Original author: Sean Morgan.
 */

#include <gtest/gtest.h>

#include <limits>
#include <stdexcept>
#include <vector>

namespace {

aerowatch::ConfigurationManager multipleSensorManager() {
    return aerowatch::ConfigurationManager({
        aerowatch::SensorConfig(
            "TEMP-000001", "TEMPERATURE", 20.0, 30.0),
        aerowatch::SensorConfig(
            "PRESS-000002", "PRESSURE", 980.0, 1020.0),
    });
}

} // namespace

TEST(AnomalyDetectorTests, ClassifiesBelowRangeAsLow) {
    aerowatch::SensorConfig config(
        "TEMP-000001", "TEMPERATURE", 20.0, 30.0);
    aerowatch::AnomalyDetector detector;

    EXPECT_EQ(detector.evaluate(19.99, config),
              aerowatch::SensorStatus::LOW);
}

TEST(AnomalyDetectorTests, ClassifiesAboveRangeAsHigh) {
    aerowatch::SensorConfig config(
        "TEMP-000001", "TEMPERATURE", 20.0, 30.0);
    aerowatch::AnomalyDetector detector;

    EXPECT_EQ(detector.evaluate(30.01, config),
              aerowatch::SensorStatus::HIGH);
}

TEST(AnomalyDetectorTests, ClassifiesInsideRangeAsNormal) {
    aerowatch::SensorConfig config(
        "TEMP-000001", "TEMPERATURE", 20.0, 30.0);
    aerowatch::AnomalyDetector detector;

    EXPECT_EQ(detector.evaluate(25.0, config),
              aerowatch::SensorStatus::NORMAL);
}

TEST(AnomalyDetectorTests, TreatsBothBoundariesAsNormal) {
    aerowatch::SensorConfig config(
        "TEMP-000001", "TEMPERATURE", 20.0, 30.0);
    aerowatch::AnomalyDetector detector;

    EXPECT_EQ(detector.evaluate(20.0, config),
              aerowatch::SensorStatus::NORMAL);
    EXPECT_EQ(detector.evaluate(30.0, config),
              aerowatch::SensorStatus::NORMAL);
}

TEST(AnomalyDetectorTests, UsesEachSensorsOwnThresholds) {
    aerowatch::ConfigurationManager manager = multipleSensorManager();
    aerowatch::AnomalyDetector detector;
    const std::vector<aerowatch::TelemetryRecord> records({
        aerowatch::TelemetryRecord(
            "TEMP-000001", "2026-12-25T12:00:00Z",
            "TEMPERATURE", 19.0),
        aerowatch::TelemetryRecord(
            "PRESS-000002", "2026-12-25T12:00:01Z",
            "PRESSURE", 1021.0),
        aerowatch::TelemetryRecord(
            "TEMP-000001", "2026-12-25T12:00:02Z",
            "TEMPERATURE", 20.0),
    });

    const std::vector<aerowatch::SensorStatus> results =
        detector.evaluate(records, manager);

    ASSERT_EQ(results.size(), 3u);
    EXPECT_EQ(results[0], aerowatch::SensorStatus::LOW);
    EXPECT_EQ(results[1], aerowatch::SensorStatus::HIGH);
    EXPECT_EQ(results[2], aerowatch::SensorStatus::NORMAL);
}

TEST(AnomalyDetectorTests, RejectsUnknownSensorAndInvalidReading) {
    aerowatch::ConfigurationManager manager = multipleSensorManager();
    aerowatch::AnomalyDetector detector;
    aerowatch::TelemetryRecord unknown(
        "VOLT-000004", "2026-12-25T12:00:00Z", "VOLTAGE", 12.0);

    EXPECT_THROW(detector.evaluate(unknown, manager),
                 std::invalid_argument);
    EXPECT_THROW(detector.evaluate(
                     std::numeric_limits<double>::quiet_NaN(),
                     20.0, 30.0),
                 std::invalid_argument);
}
