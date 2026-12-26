#pragma once

/**
 * @file Alert.h
 * @brief Declares the diagnostic alert data model.
 */

#include <cstddef>
#include <string>

namespace aerowatch {

enum class AlertSeverity {
    LOW,
    MEDIUM,
    HIGH
};

class Alert {
public:
    Alert(std::string alertId,
          std::string sensorId,
          std::string timestamp,
          double recordedValue,
          std::string severity,
          std::string description);

    Alert(std::string alertId,
          std::string sensorId,
          std::string timestamp,
          std::string sensorType,
          double recordedValue,
          double minimumThreshold,
          double maximumThreshold,
          std::string severity,
          std::string description);

    const std::string& alertId() const noexcept;
    const std::string& id() const noexcept;
    const std::string& sensorId() const noexcept;
    const std::string& timestamp() const noexcept;
    const std::string& sensorType() const noexcept;
    double recordedValue() const noexcept;
    double value() const noexcept;
    double minimumThreshold() const noexcept;
    double maximumThreshold() const noexcept;
    const std::string& severity() const noexcept;
    const std::string& description() const noexcept;

    bool isValid() const noexcept;

    static std::string severityToString(AlertSeverity severity);
    static AlertSeverity severityFromString(const std::string& severity);

private:
    std::string alertId_;
    std::string sensorId_;
    std::string timestamp_;
    std::string sensorType_;
    double recordedValue_;
    double minimumThreshold_;
    double maximumThreshold_;
    std::string severity_;
    std::string description_;
};

} // namespace aerowatch
