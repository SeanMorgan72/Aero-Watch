#pragma once

#include <cstddef>
#include <string>

namespace aerowatch {

class TelemetryRecord {
public:
    TelemetryRecord(std::string sensorId,
                    std::string timestamp,
                    std::string sensorType,
                    double value);

    const std::string& sensorId() const noexcept;
    const std::string& timestamp() const noexcept;
    const std::string& sensorType() const noexcept;
    double value() const noexcept;

    bool isValid() const noexcept;

private:
    std::string sensorId_;
    std::string timestamp_;
    std::string sensorType_;
    double value_;
};

} // namespace aerowatch
