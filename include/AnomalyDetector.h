#pragma once

#include "SensorConfig.h"
#include "TelemetryRecord.h"

#include <string>
#include <vector>

namespace aerowatch {

enum class SensorStatus {
    LOW,
    NORMAL,
    HIGH
};

using ThresholdStatus = SensorStatus;
using AnomalyStatus = SensorStatus;
using ReadingStatus = SensorStatus;

inline constexpr SensorStatus LOW = SensorStatus::LOW;
inline constexpr SensorStatus NORMAL = SensorStatus::NORMAL;
inline constexpr SensorStatus HIGH = SensorStatus::HIGH;

class AnomalyDetector {
public:
    static SensorStatus evaluate(double value,
                          const SensorConfig& configuration);
    static SensorStatus evaluate(const TelemetryRecord& record,
                          const SensorConfig& configuration);
    static SensorStatus evaluate(const TelemetryRecord& record,
                          const ConfigurationManager& manager);
    static SensorStatus evaluate(double value,
                          double minimum,
                          double maximum);

    static std::vector<SensorStatus> evaluate(
        const std::vector<TelemetryRecord>& records,
        const ConfigurationManager& manager);

    static SensorStatus evaluateReading(
        double value,
        const SensorConfig& configuration);
    static std::string toString(SensorStatus status);
};

} // namespace aerowatch
