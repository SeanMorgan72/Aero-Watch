#pragma once

/**
 * @file AlertManager.h
 * @brief Generates and retrieves diagnostic alerts for anomaly results.
 */

#include "Alert.h"
#include "AnomalyDetector.h"
#include "SensorConfig.h"
#include "TelemetryRecord.h"

#include <optional>
#include <string>
#include <vector>

namespace aerowatch {

class AlertManager {
public:
    AlertManager() = default;
    explicit AlertManager(const SeverityRules& severityRules);
    void setSeverityRules(const SeverityRules& severityRules);
    const SeverityRules& severityRules() const noexcept;

    static AlertSeverity classifySeverity(
        const TelemetryRecord& record,
        DetectionStatus status,
        const SensorConfig& configuration);
    static AlertSeverity classifySeverity(
        const TelemetryRecord& record,
        DetectionStatus status,
        const SensorConfig& configuration,
        const SeverityRules& rules);

    Alert createAlert(const TelemetryRecord& record,
                      DetectionStatus status);
    Alert createAlert(const TelemetryRecord& record,
                      DetectionStatus status,
                      const SensorConfig& configuration);
    Alert createAlert(const TelemetryRecord& record,
                      DetectionStatus status,
                      const std::string& severity);
    Alert generateAlert(const TelemetryRecord& record,
                        DetectionStatus status);
    Alert generateAlert(const TelemetryRecord& record,
                        DetectionStatus status,
                        const SensorConfig& configuration);

    std::optional<Alert> process(const TelemetryRecord& record,
                                 DetectionStatus status);
    std::optional<Alert> process(const TelemetryRecord& record,
                                 DetectionStatus status,
                                 const SensorConfig& configuration);

    std::vector<Alert> createAlerts(
        const std::vector<TelemetryRecord>& records,
        const ConfigurationManager& manager);

    void publishAlert(const Alert& alert);
    const std::vector<Alert>& alerts() const noexcept;
    std::vector<Alert> getAlerts() const;

private:
    std::string nextAlertId();
    Alert createAlertWithConfiguration(
        const TelemetryRecord& record,
        DetectionStatus status,
        const SensorConfig* configuration,
        const std::string& severity);

    std::vector<Alert> alerts_;
    SeverityRules severityRules_;
    bool severityRulesConfigured_ = false;
};

} // namespace aerowatch
