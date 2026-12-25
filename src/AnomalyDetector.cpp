#include "AnomalyDetector.h"

/**
 * @file AnomalyDetector.cpp
 * @brief Implements threshold-based classification of sensor readings.
 *
 * Validates thresholds and readings, resolves sensor-specific configuration,
 * and converts values into LOW, NORMAL, or HIGH statuses. This implementation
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

SensorStatus AnomalyDetector::evaluate(
    double value,
    const SensorConfig& configuration) {
    return evaluate(value,
                    configuration.minimumThreshold(),
                    configuration.maximumThreshold());
}

SensorStatus AnomalyDetector::evaluate(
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

SensorStatus AnomalyDetector::evaluate(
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

SensorStatus AnomalyDetector::evaluate(
    double value,
    double minimum,
    double maximum) {
    if (!std::isfinite(value)) {
        throw std::invalid_argument("sensor reading must be a finite number");
    }
    validateThresholds(minimum, maximum);
    if (value < minimum) {
        return SensorStatus::LOW;
    }
    if (value > maximum) {
        return SensorStatus::HIGH;
    }
    return SensorStatus::NORMAL;
}

std::vector<SensorStatus> AnomalyDetector::evaluate(
    const std::vector<TelemetryRecord>& records,
    const ConfigurationManager& manager) {
    std::vector<SensorStatus> results;
    results.reserve(records.size());
    for (const TelemetryRecord& record : records) {
        results.emplace_back(evaluate(record, manager));
    }
    return results;
}

SensorStatus AnomalyDetector::evaluateReading(
    double value,
    const SensorConfig& configuration) {
    return AnomalyDetector{}.evaluate(value, configuration);
}

std::string AnomalyDetector::toString(SensorStatus status) {
    switch (status) {
    case SensorStatus::LOW:
        return "LOW";
    case SensorStatus::NORMAL:
        return "NORMAL";
    case SensorStatus::HIGH:
        return "HIGH";
    }
    throw std::invalid_argument("unknown sensor status");
}

} // namespace aerowatch
