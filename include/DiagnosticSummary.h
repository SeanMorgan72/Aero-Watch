#pragma once

#include "AnomalyDetector.h"

#include <cstddef>
#include <iosfwd>
#include <map>
#include <string>

namespace aerowatch {

struct SensorDiagnosticStats {
    std::size_t readings = 0;
    std::size_t alerts = 0;
    std::size_t belowMinimum = 0;
    std::size_t aboveMaximum = 0;
    double minimumAlertValue = 0.0;
    double maximumAlertValue = 0.0;
};

class DiagnosticSummary {
public:
    void record(const std::string& sensorId,
                double value,
                DetectionStatus status);

    std::size_t totalAlerts() const noexcept;
    std::size_t belowMinimumCount() const noexcept;
    std::size_t aboveMaximumCount() const noexcept;
    const std::map<std::string, SensorDiagnosticStats>& sensors() const noexcept;

    void print(std::ostream& output, bool final = false) const;

private:
    std::size_t belowMinimumCount_ = 0;
    std::size_t aboveMaximumCount_ = 0;
    std::map<std::string, SensorDiagnosticStats> sensors_;
};

} // namespace aerowatch
