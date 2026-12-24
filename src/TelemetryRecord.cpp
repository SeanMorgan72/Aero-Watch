#include "TelemetryRecord.h"

#include <cmath>
#include <utility>

namespace aerowatch {

TelemetryRecord::TelemetryRecord(std::string sensorId,
                                 std::string timestamp,
                                 std::string sensorType,
                                 double value)
    : sensorId_(std::move(sensorId)),
      timestamp_(std::move(timestamp)),
      sensorType_(std::move(sensorType)),
      value_(value) {}

const std::string& TelemetryRecord::sensorId() const noexcept {
    return sensorId_;
}

const std::string& TelemetryRecord::timestamp() const noexcept {
    return timestamp_;
}

const std::string& TelemetryRecord::sensorType() const noexcept {
    return sensorType_;
}

double TelemetryRecord::value() const noexcept {
    return value_;
}

bool TelemetryRecord::isValid() const noexcept {
    return !sensorId_.empty()
        && !timestamp_.empty()
        && !sensorType_.empty()
        && std::isfinite(value_);
}

} // namespace aerowatch
