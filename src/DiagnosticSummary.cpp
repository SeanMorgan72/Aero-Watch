#include "DiagnosticSummary.h"

#include <cmath>
#include <iomanip>
#include <ostream>

namespace aerowatch {

void DiagnosticSummary::record(const std::string& sensorId,
                              double value,
                              DetectionStatus status) {
    SensorDiagnosticStats& stats = sensors_[sensorId];
    ++stats.readings;

    if (status == DetectionStatus::NORMAL) {
        return;
    }

    ++stats.alerts;
    if (status == DetectionStatus::BELOW_MINIMUM) {
        ++belowMinimumCount_;
        ++stats.belowMinimum;
    } else if (status == DetectionStatus::ABOVE_MAXIMUM) {
        ++aboveMaximumCount_;
        ++stats.aboveMaximum;
    }

    if (stats.alerts == 1) {
        stats.minimumAlertValue = value;
        stats.maximumAlertValue = value;
    } else {
        stats.minimumAlertValue =
            std::min(stats.minimumAlertValue, value);
        stats.maximumAlertValue =
            std::max(stats.maximumAlertValue, value);
    }
}

std::size_t DiagnosticSummary::totalAlerts() const noexcept {
    return belowMinimumCount_ + aboveMaximumCount_;
}

std::size_t DiagnosticSummary::belowMinimumCount() const noexcept {
    return belowMinimumCount_;
}

std::size_t DiagnosticSummary::aboveMaximumCount() const noexcept {
    return aboveMaximumCount_;
}

const std::map<std::string, SensorDiagnosticStats>&
DiagnosticSummary::sensors() const noexcept {
    return sensors_;
}

void DiagnosticSummary::print(std::ostream& output, bool final) const {
    output << "\n=== AeroWatch Diagnostic Summary"
           << (final ? " (Final)" : " (Updated)")
           << " ===\n";
    output << "Total alerts: " << totalAlerts() << '\n';
    output << "Detection counts:\n";
    output << "  BELOW_MINIMUM: " << belowMinimumCount_ << '\n';
    output << "  ABOVE_MAXIMUM: " << aboveMaximumCount_ << '\n';
    output << "Sensor statistics:\n";
    if (sensors_.empty()) {
        output << "  No telemetry records processed.\n";
        output.flush();
        return;
    }

    output << std::setprecision(12);
    for (const auto& entry : sensors_) {
        const SensorDiagnosticStats& stats = entry.second;
        output << "  " << entry.first
               << ": readings=" << stats.readings
               << ", alerts=" << stats.alerts
               << ", below_minimum=" << stats.belowMinimum
               << ", above_maximum=" << stats.aboveMaximum;
        if (stats.alerts > 0) {
            output << ", alert_value_range=["
                   << stats.minimumAlertValue << ", "
                   << stats.maximumAlertValue << ']';
        }
        output << '\n';
    }
    output.flush();
}

} // namespace aerowatch
