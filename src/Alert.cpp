#include "Alert.h"

#include "TelemetryRecord.h"

#include <cmath>
#include <regex>
#include <stdexcept>
#include <utility>

namespace aerowatch {

Alert::Alert(std::string alertId,
             std::string sensorId,
             std::string timestamp,
             double recordedValue,
             std::string severity,
             std::string description)
    : alertId_(std::move(alertId)),
      sensorId_(std::move(sensorId)),
      timestamp_(std::move(timestamp)),
      sensorType_(),
      recordedValue_(recordedValue),
      minimumThreshold_(0.0),
      maximumThreshold_(0.0),
      severity_(std::move(severity)),
      description_(std::move(description)) {}

Alert::Alert(std::string alertId,
             std::string sensorId,
             std::string timestamp,
             std::string sensorType,
             double recordedValue,
             double minimumThreshold,
             double maximumThreshold,
             std::string severity,
             std::string description)
    : alertId_(std::move(alertId)),
      sensorId_(std::move(sensorId)),
      timestamp_(std::move(timestamp)),
      sensorType_(std::move(sensorType)),
      recordedValue_(recordedValue),
      minimumThreshold_(minimumThreshold),
      maximumThreshold_(maximumThreshold),
      severity_(std::move(severity)),
      description_(std::move(description)) {}

const std::string& Alert::alertId() const noexcept { return alertId_; }
const std::string& Alert::id() const noexcept { return alertId_; }
const std::string& Alert::sensorId() const noexcept { return sensorId_; }
const std::string& Alert::timestamp() const noexcept { return timestamp_; }
const std::string& Alert::sensorType() const noexcept { return sensorType_; }
double Alert::recordedValue() const noexcept { return recordedValue_; }
double Alert::value() const noexcept { return recordedValue_; }
double Alert::minimumThreshold() const noexcept { return minimumThreshold_; }
double Alert::maximumThreshold() const noexcept { return maximumThreshold_; }
const std::string& Alert::severity() const noexcept { return severity_; }
const std::string& Alert::description() const noexcept { return description_; }

bool Alert::isValid() const noexcept {
    static const std::regex sensorIdPattern(R"(^[A-Z]{3,5}-[0-9]{6}$)");
    bool severityValid = severity_ == "INFO"
        || severity_ == "LOW"
        || severity_ == "MEDIUM"
        || severity_ == "HIGH"
        || severity_ == "CRITICAL";
    bool sensorTypeValid = sensorType_.empty()
        || sensorType_ == "TEMPERATURE"
        || sensorType_ == "PRESSURE"
        || sensorType_ == "VIBRATION"
        || sensorType_ == "VOLTAGE";
    return !alertId_.empty()
        && std::regex_match(sensorId_, sensorIdPattern)
        && !timestamp_.empty()
        && std::isfinite(recordedValue_)
        && std::isfinite(minimumThreshold_)
        && std::isfinite(maximumThreshold_)
        && severityValid
        && sensorTypeValid
        && !description_.empty();
}

std::string Alert::severityToString(AlertSeverity severity) {
    switch (severity) {
    case AlertSeverity::INFO:
        return "INFO";
    case AlertSeverity::LOW:
        return "LOW";
    case AlertSeverity::MEDIUM:
        return "MEDIUM";
    case AlertSeverity::HIGH:
        return "HIGH";
    case AlertSeverity::CRITICAL:
        return "CRITICAL";
    }
    throw std::invalid_argument("unknown alert severity");
}

AlertSeverity Alert::severityFromString(const std::string& severity) {
    if (severity == "INFO") {
        return AlertSeverity::INFO;
    }
    if (severity == "LOW") {
        return AlertSeverity::LOW;
    }
    if (severity == "MEDIUM") {
        return AlertSeverity::MEDIUM;
    }
    if (severity == "HIGH") {
        return AlertSeverity::HIGH;
    }
    if (severity == "CRITICAL") {
        return AlertSeverity::CRITICAL;
    }
    throw std::invalid_argument("unknown alert severity: " + severity);
}

bool SeverityRules::isValid() const noexcept {
    return std::isfinite(infoMaximum)
        && std::isfinite(lowMaximum)
        && std::isfinite(mediumMaximum)
        && std::isfinite(highMaximum)
        && infoMaximum >= 0.0
        && infoMaximum < lowMaximum
        && lowMaximum < mediumMaximum
        && mediumMaximum < highMaximum;
}

} // namespace aerowatch
