#include "AlertManager.h"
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

#include <cmath>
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

TEST(AnomalyDetectorTests, ClassifiesBelowRangeAsBelowMinimum) {
    aerowatch::SensorConfig config(
        "TEMP-000001", "TEMPERATURE", 20.0, 30.0);
    aerowatch::AnomalyDetector detector;

    EXPECT_EQ(detector.evaluate(19.99, config),
              aerowatch::DetectionStatus::BELOW_MINIMUM);
}

TEST(AnomalyDetectorTests, ClassifiesAboveRangeAsAboveMaximum) {
    aerowatch::SensorConfig config(
        "TEMP-000001", "TEMPERATURE", 20.0, 30.0);
    aerowatch::AnomalyDetector detector;

    EXPECT_EQ(detector.evaluate(30.01, config),
              aerowatch::DetectionStatus::ABOVE_MAXIMUM);
}

TEST(AnomalyDetectorTests, ClassifiesInsideRangeAsNormal) {
    aerowatch::SensorConfig config(
        "TEMP-000001", "TEMPERATURE", 20.0, 30.0);
    aerowatch::AnomalyDetector detector;

    EXPECT_EQ(detector.evaluate(25.0, config),
              aerowatch::DetectionStatus::NORMAL);
}

TEST(AnomalyDetectorTests, TreatsBothBoundariesAsNormal) {
    aerowatch::SensorConfig config(
        "TEMP-000001", "TEMPERATURE", 20.0, 30.0);
    aerowatch::AnomalyDetector detector;

    EXPECT_EQ(detector.evaluate(20.0, config),
              aerowatch::DetectionStatus::NORMAL);
    EXPECT_EQ(detector.evaluate(30.0, config),
              aerowatch::DetectionStatus::NORMAL);
}

TEST(AnomalyDetectorTests, ClassifiesNormalReadingsInsideThresholds) {
    aerowatch::AnomalyDetector detector;

    for (const double value : {-100.0, 0.0, 20.0, 25.0, 30.0, 100.0}) {
        if (value < 20.0) {
            EXPECT_EQ(detector.evaluate(value, 20.0, 30.0),
                      aerowatch::DetectionStatus::BELOW_MINIMUM);
        } else if (value > 30.0) {
            EXPECT_EQ(detector.evaluate(value, 20.0, 30.0),
                      aerowatch::DetectionStatus::ABOVE_MAXIMUM);
        } else {
            EXPECT_EQ(detector.evaluate(value, 20.0, 30.0),
                      aerowatch::DetectionStatus::NORMAL);
        }
    }
}

TEST(AnomalyDetectorTests, UsesExactThresholdNeighborsForClassification) {
    aerowatch::AnomalyDetector detector;
    const double justBelowMinimum =
        std::nextafter(20.0, -std::numeric_limits<double>::infinity());
    const double justAboveMaximum =
        std::nextafter(30.0, std::numeric_limits<double>::infinity());

    EXPECT_EQ(detector.evaluate(justBelowMinimum, 20.0, 30.0),
              aerowatch::DetectionStatus::BELOW_MINIMUM);
    EXPECT_EQ(detector.evaluate(20.0, 20.0, 30.0),
              aerowatch::DetectionStatus::NORMAL);
    EXPECT_EQ(detector.evaluate(30.0, 20.0, 30.0),
              aerowatch::DetectionStatus::NORMAL);
    EXPECT_EQ(detector.evaluate(justAboveMaximum, 20.0, 30.0),
              aerowatch::DetectionStatus::ABOVE_MAXIMUM);
}

TEST(AnomalyDetectorTests, SupportsEqualMinimumAndMaximumThresholds) {
    aerowatch::AnomalyDetector detector;

    EXPECT_EQ(detector.evaluate(10.0, 10.0, 10.0),
              aerowatch::DetectionStatus::NORMAL);
    EXPECT_EQ(detector.evaluate(
                  std::nextafter(10.0,
                                 -std::numeric_limits<double>::infinity()),
                  10.0, 10.0),
              aerowatch::DetectionStatus::BELOW_MINIMUM);
    EXPECT_EQ(detector.evaluate(
                  std::nextafter(10.0,
                                 std::numeric_limits<double>::infinity()),
                  10.0, 10.0),
              aerowatch::DetectionStatus::ABOVE_MAXIMUM);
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

    const std::vector<aerowatch::DetectionStatus> results =
        detector.evaluate(records, manager);

    ASSERT_EQ(results.size(), 3u);
    EXPECT_EQ(results[0], aerowatch::DetectionStatus::BELOW_MINIMUM);
    EXPECT_EQ(results[1], aerowatch::DetectionStatus::ABOVE_MAXIMUM);
    EXPECT_EQ(results[2], aerowatch::DetectionStatus::NORMAL);
}

TEST(AnomalyDetectorTests, ConvertsAllDetectionStatusesToOutput) {
    EXPECT_EQ(aerowatch::AnomalyDetector::toString(
                  aerowatch::DetectionStatus::NORMAL),
              "NORMAL");
    EXPECT_EQ(aerowatch::AnomalyDetector::toString(
                  aerowatch::DetectionStatus::BELOW_MINIMUM),
              "BELOW_MINIMUM");
    EXPECT_EQ(aerowatch::AnomalyDetector::toString(
                  aerowatch::DetectionStatus::ABOVE_MAXIMUM),
              "ABOVE_MAXIMUM");

    EXPECT_EQ(aerowatch::AnomalyDetector::toHumanReadableString(
                  aerowatch::DetectionStatus::NORMAL),
              "Normal");
    EXPECT_EQ(aerowatch::AnomalyDetector::toHumanReadableString(
                  aerowatch::DetectionStatus::BELOW_MINIMUM),
              "Below minimum");
    EXPECT_EQ(aerowatch::AnomalyDetector::toHumanReadableString(
                  aerowatch::DetectionStatus::ABOVE_MAXIMUM),
              "Above maximum");
}

TEST(AnomalyDetectorTests, RejectsUnknownSensorAndInvalidReading) {
    aerowatch::ConfigurationManager manager = multipleSensorManager();
    aerowatch::AnomalyDetector detector;
    aerowatch::TelemetryRecord unknown(
        "VOLT-000004", "2026-12-25T12:00:00Z", "VOLTAGE", 12.0);

    EXPECT_THROW(detector.evaluate(unknown, manager),
                 std::invalid_argument);
}

TEST(AnomalyDetectorTests, RejectsNaNPositiveInfinityAndNegativeInfinity) {
    aerowatch::AnomalyDetector detector;
    aerowatch::SensorConfig config(
        "TEMP-000001", "TEMPERATURE", 20.0, 30.0);
    const double invalidValues[] = {
        std::numeric_limits<double>::quiet_NaN(),
        std::numeric_limits<double>::infinity(),
        -std::numeric_limits<double>::infinity(),
    };

    for (const double value : invalidValues) {
        EXPECT_THROW(detector.evaluate(value, config),
                     std::invalid_argument);
        EXPECT_THROW(detector.evaluate(value, 20.0, 30.0),
                     std::invalid_argument);
        EXPECT_THROW(detector.evaluateReading(value, config),
                     std::invalid_argument);

        aerowatch::TelemetryRecord record(
            "TEMP-000001", "2026-12-25T12:00:00Z",
            "TEMPERATURE", value);
        EXPECT_THROW(detector.evaluate(record, config),
                     std::invalid_argument);
    }
}

TEST(AnomalyDetectorTests, RejectsInvalidThresholdInputs) {
    aerowatch::AnomalyDetector detector;
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double infinity = std::numeric_limits<double>::infinity();

    EXPECT_THROW(detector.evaluate(25.0, nan, 30.0),
                 std::invalid_argument);
    EXPECT_THROW(detector.evaluate(25.0, 20.0, nan),
                 std::invalid_argument);
    EXPECT_THROW(detector.evaluate(25.0, -infinity, 30.0),
                 std::invalid_argument);
    EXPECT_THROW(detector.evaluate(25.0, 20.0, infinity),
                 std::invalid_argument);
    EXPECT_THROW(detector.evaluate(25.0, 30.0, 20.0),
                 std::invalid_argument);

    aerowatch::SensorConfig invalidConfig(
        "TEMP-000001", "TEMPERATURE", nan, 30.0);
    EXPECT_THROW(detector.evaluate(25.0, invalidConfig),
                 std::invalid_argument);
}

TEST(AnomalyDetectorTests, CreatesCompleteAlertForBelowMinimumReading) {
    aerowatch::SensorConfig config(
        "TEMP-000001", "TEMPERATURE", 20.0, 30.0);
    aerowatch::TelemetryRecord record(
        "TEMP-000001", "2026-12-25T12:00:00Z",
        "TEMPERATURE", 19.0);
    aerowatch::AlertManager manager;

    aerowatch::Alert alert =
        manager.createAlert(record,
                            aerowatch::DetectionStatus::BELOW_MINIMUM,
                            config);

    EXPECT_FALSE(alert.alertId().empty());
    EXPECT_EQ(alert.sensorId(), "TEMP-000001");
    EXPECT_DOUBLE_EQ(alert.recordedValue(), 19.0);
    EXPECT_EQ(alert.timestamp(), "2026-12-25T12:00:00Z");
    EXPECT_EQ(alert.sensorType(), "TEMPERATURE");
    EXPECT_DOUBLE_EQ(alert.minimumThreshold(), 20.0);
    EXPECT_DOUBLE_EQ(alert.maximumThreshold(), 30.0);
    EXPECT_NE(alert.description().find("below the minimum threshold"),
              std::string::npos);
    EXPECT_NE(alert.description().find("TEMP-000001"),
              std::string::npos);
    EXPECT_EQ(manager.alerts().size(), 1u);
}

TEST(AnomalyDetectorTests, CreatesUniqueAlertsForRepeatedAnomalies) {
    aerowatch::SensorConfig config(
        "TEMP-000001", "TEMPERATURE", 20.0, 30.0);
    aerowatch::TelemetryRecord record(
        "TEMP-000001", "2026-12-25T12:00:00Z",
        "TEMPERATURE", 31.0);
    aerowatch::AlertManager manager;

    aerowatch::Alert first =
        manager.createAlert(record,
                            aerowatch::DetectionStatus::ABOVE_MAXIMUM,
                            config);
    aerowatch::Alert second =
        manager.createAlert(record,
                            aerowatch::DetectionStatus::ABOVE_MAXIMUM,
                            config);

    EXPECT_NE(first.alertId(), second.alertId());
    EXPECT_NE(first.description().find("above the maximum threshold"),
              std::string::npos);
}

TEST(AnomalyDetectorTests, ProcessReturnsNoAlertForNormalResult) {
    aerowatch::SensorConfig config(
        "TEMP-000001", "TEMPERATURE", 20.0, 30.0);
    aerowatch::TelemetryRecord record(
        "TEMP-000001", "2026-12-25T12:00:00Z",
        "TEMPERATURE", 25.0);
    aerowatch::AlertManager manager;

    EXPECT_FALSE(manager.process(
        record, aerowatch::DetectionStatus::NORMAL, config).has_value());
    EXPECT_TRUE(manager.alerts().empty());
}

TEST(AnomalyDetectorTests, GeneratesAlertsOnlyForAnomaliesAcrossRecords) {
    aerowatch::ConfigurationManager managerConfig(
        {aerowatch::SensorConfig(
             "TEMP-000001", "TEMPERATURE", 20.0, 30.0)});
    const std::vector<aerowatch::TelemetryRecord> records({
        aerowatch::TelemetryRecord(
            "TEMP-000001", "2026-12-25T12:00:00Z",
            "TEMPERATURE", 25.0),
        aerowatch::TelemetryRecord(
            "TEMP-000001", "2026-12-25T12:00:01Z",
            "TEMPERATURE", 19.0),
    });
    aerowatch::AlertManager alerts;

    const std::vector<aerowatch::Alert> generated =
        alerts.createAlerts(records, managerConfig);

    ASSERT_EQ(generated.size(), 1u);
    EXPECT_EQ(generated.front().sensorId(), "TEMP-000001");
    EXPECT_EQ(generated.front().recordedValue(), 19.0);
}

TEST(AnomalyDetectorTests, ConvertsAndValidatesFiveAlertSeverityLevels) {
    const aerowatch::AlertSeverity severities[] = {
        aerowatch::AlertSeverity::INFO,
        aerowatch::AlertSeverity::LOW,
        aerowatch::AlertSeverity::MEDIUM,
        aerowatch::AlertSeverity::HIGH,
        aerowatch::AlertSeverity::CRITICAL,
    };
    const char* names[] = {"INFO", "LOW", "MEDIUM", "HIGH", "CRITICAL"};
    for (std::size_t index = 0; index < 5u; ++index) {
        EXPECT_EQ(aerowatch::Alert::severityToString(severities[index]),
                  names[index]);
        EXPECT_EQ(aerowatch::Alert::severityFromString(names[index]),
                  severities[index]);
    }
    EXPECT_THROW(aerowatch::Alert::severityFromString("UNKNOWN"),
                 std::invalid_argument);
}

TEST(AnomalyDetectorTests, AssignsSeverityFromDeviationRules) {
    aerowatch::SensorConfig config(
        "TEMP-000001", "TEMPERATURE", 20.0, 30.0);
    aerowatch::AlertManager manager;

    const aerowatch::TelemetryRecord info(
        "TEMP-000001", "2026-12-25T12:00:00Z", "TEMPERATURE", 30.4);
    const aerowatch::TelemetryRecord low(
        "TEMP-000001", "2026-12-25T12:00:01Z", "TEMPERATURE", 30.8);
    const aerowatch::TelemetryRecord medium(
        "TEMP-000001", "2026-12-25T12:00:02Z", "TEMPERATURE", 32.0);
    const aerowatch::TelemetryRecord high(
        "TEMP-000001", "2026-12-25T12:00:03Z", "TEMPERATURE", 34.0);
    const aerowatch::TelemetryRecord critical(
        "TEMP-000001", "2026-12-25T12:00:04Z", "TEMPERATURE", 36.0);

    EXPECT_EQ(aerowatch::AlertManager::classifySeverity(
                  info, aerowatch::DetectionStatus::ABOVE_MAXIMUM, config),
              aerowatch::AlertSeverity::INFO);
    EXPECT_EQ(aerowatch::AlertManager::classifySeverity(
                  low, aerowatch::DetectionStatus::ABOVE_MAXIMUM, config),
              aerowatch::AlertSeverity::LOW);
    EXPECT_EQ(aerowatch::AlertManager::classifySeverity(
                  medium, aerowatch::DetectionStatus::ABOVE_MAXIMUM, config),
              aerowatch::AlertSeverity::MEDIUM);
    EXPECT_EQ(aerowatch::AlertManager::classifySeverity(
                  high, aerowatch::DetectionStatus::ABOVE_MAXIMUM, config),
              aerowatch::AlertSeverity::HIGH);
    EXPECT_EQ(aerowatch::AlertManager::classifySeverity(
                  critical, aerowatch::DetectionStatus::ABOVE_MAXIMUM, config),
              aerowatch::AlertSeverity::CRITICAL);
}

TEST(AnomalyDetectorTests, SupportsCustomSeverityRules) {
    aerowatch::SeverityRules rules;
    rules.infoMaximum = 0.0;
    rules.lowMaximum = 0.05;
    rules.mediumMaximum = 0.10;
    rules.highMaximum = 0.20;
    aerowatch::SensorConfig config(
        "TEMP-000001", "TEMPERATURE", 20.0, 30.0,
        rules);
    aerowatch::TelemetryRecord record(
        "TEMP-000001", "2026-12-25T12:00:00Z",
        "TEMPERATURE", 33.0);
    aerowatch::AlertManager manager;

    aerowatch::Alert alert = manager.createAlert(
        record, aerowatch::DetectionStatus::ABOVE_MAXIMUM, config);
    EXPECT_EQ(alert.severity(), "CRITICAL");

    aerowatch::AlertManager customManager(rules);
    EXPECT_TRUE(customManager.severityRules().isValid());
}
