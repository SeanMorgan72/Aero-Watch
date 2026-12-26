#include "AnomalyDetector.h"

/**
 * @file AnomalyDetector.cpp
 * @brief Implements threshold-based classification of sensor readings.
 *
 * Validates thresholds and readings, resolves sensor-specific configuration,
 * and converts values into below-minimum, normal, or above-maximum statuses.
 * This implementation
 * forms the deterministic anomaly-processing behavior of AeroWatch.
 * Original author: Sean Morgan.
 */

#include <cmath>
#include <stdexcept>

namespace aerowatch {
namespace {

void validateThresholds(double minimum, double maximum) {
    if (!std::isfinite(minimum) || !std::isfinite(maximum)) {
        throw std::invalid_argument(
            "sensor thresholds must be finite numbers");
    }
    if (minimum > maximum) {
        throw std::invalid_argument(
            "minimum threshold exceeds maximum threshold");
    }
}

} // namespace

DetectionStatus AnomalyDetector::evaluate(
    double value,
    const SensorConfig& configuration) {
    return evaluate(value,
                    configuration.minimumThreshold(),
                    configuration.maximumThreshold());
}

DetectionStatus AnomalyDetector::evaluate(
    const TelemetryRecord& record,
    const SensorConfig& configuration) {
    if (record.sensorId() != configuration.sensorId()) {
        throw std::invalid_argument(
            "telemetry sensor '" + record.sensorId()
            + "' does not match configuration sensor '"
            + configuration.sensorId() + "'");
    }
    return evaluate(record.value(), configuration);
}

DetectionStatus AnomalyDetector::evaluate(
    const TelemetryRecord& record,
    const ConfigurationManager& manager) {
    const SensorConfig* configuration = manager.find(record.sensorId());
    if (configuration == nullptr) {
        throw std::invalid_argument(
            "no sensor configuration found for sensor '"
            + record.sensorId() + "'");
    }
    return evaluate(record, *configuration);
}

DetectionStatus AnomalyDetector::evaluate(
    double value,
    double minimum,
    double maximum) {
    if (!std::isfinite(value)) {
        throw std::invalid_argument("sensor reading must be a finite number");
    }
    validateThresholds(minimum, maximum);
    if (value < minimum) {
        return DetectionStatus::BELOW_MINIMUM;
    }
    if (value > maximum) {
        return DetectionStatus::ABOVE_MAXIMUM;
    }
    return DetectionStatus::NORMAL;
}

std::vector<DetectionStatus> AnomalyDetector::evaluate(
    const std::vector<TelemetryRecord>& records,
    const ConfigurationManager& manager) {
    std::vector<DetectionStatus> results;
    results.reserve(records.size());
    for (const TelemetryRecord& record : records) {
        results.emplace_back(evaluate(record, manager));
    }
    return results;
}

DetectionStatus AnomalyDetector::evaluateReading(
    double value,
    const SensorConfig& configuration) {
    return AnomalyDetector{}.evaluate(value, configuration);
}

std::string AnomalyDetector::toString(DetectionStatus status) {
    switch (status) {
    case DetectionStatus::NORMAL:
        return "NORMAL";
    case DetectionStatus::BELOW_MINIMUM:
        return "BELOW_MINIMUM";
    case DetectionStatus::ABOVE_MAXIMUM:
        return "ABOVE_MAXIMUM";
    }
    throw std::invalid_argument("unknown detection status");
}

std::string AnomalyDetector::toHumanReadableString(
    DetectionStatus status) {
    switch (status) {
    case DetectionStatus::NORMAL:
        return "Normal";
    case DetectionStatus::BELOW_MINIMUM:
        return "Below minimum";
    case DetectionStatus::ABOVE_MAXIMUM:
        return "Above maximum";
    }
    throw std::invalid_argument("unknown detection status");
}

} // namespace aerowatch
