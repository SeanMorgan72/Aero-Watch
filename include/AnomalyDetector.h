#pragma once

/**
 * @file AnomalyDetector.h
 * @brief Declares threshold-based sensor status evaluation.
 *
 * Provides the public anomaly-detection API used by the C++ application and
 * tests to classify readings as below minimum, normal, or above maximum. This component is a core
 * part of the telemetry-processing layer and consumes sensor configuration.
 * Original author: Sean Morgan.
 */

#include "SensorConfig.h"
#include "TelemetryRecord.h"

#include <string>
#include <vector>

namespace aerowatch {

enum class DetectionStatus {
    NORMAL,
    BELOW_MINIMUM,
    ABOVE_MAXIMUM,
    LOW = BELOW_MINIMUM,
    HIGH = ABOVE_MAXIMUM
};

using SensorStatus = DetectionStatus;
using ThresholdStatus = DetectionStatus;
using AnomalyStatus = DetectionStatus;
using ReadingStatus = DetectionStatus;

inline constexpr DetectionStatus NORMAL = DetectionStatus::NORMAL;
inline constexpr DetectionStatus BELOW_MINIMUM = DetectionStatus::BELOW_MINIMUM;
inline constexpr DetectionStatus ABOVE_MAXIMUM = DetectionStatus::ABOVE_MAXIMUM;
inline constexpr DetectionStatus LOW = DetectionStatus::LOW;
inline constexpr DetectionStatus HIGH = DetectionStatus::HIGH;

class AnomalyDetector {
public:
    static DetectionStatus evaluate(double value,
                                    const SensorConfig& configuration);
    static DetectionStatus evaluate(const TelemetryRecord& record,
                                    const SensorConfig& configuration);
    static DetectionStatus evaluate(const TelemetryRecord& record,
                                    const ConfigurationManager& manager);
    static DetectionStatus evaluate(double value,
                                    double minimum,
                                    double maximum);

    static std::vector<DetectionStatus> evaluate(
        const std::vector<TelemetryRecord>& records,
        const ConfigurationManager& manager);

    static DetectionStatus evaluateReading(
        double value,
        const SensorConfig& configuration);
    static std::string toString(DetectionStatus status);
    static std::string toHumanReadableString(DetectionStatus status);
};

} // namespace aerowatch
