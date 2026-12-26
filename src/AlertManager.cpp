#include "AlertManager.h"

#include <atomic>
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <cmath>

namespace aerowatch {
namespace {

std::atomic<unsigned long long> alertSequence {0};

std::string formatValue(double value) {
    std::ostringstream output;
    output << std::setprecision(12) << value;
    return output.str();
}

} // namespace

AlertManager::AlertManager(const SeverityRules& severityRules)
    : severityRules_(severityRules),
      severityRulesConfigured_(true) {
    if (!severityRules_.isValid()) {
        throw std::invalid_argument("invalid severity classification rules");
    }
}

void AlertManager::setSeverityRules(const SeverityRules& severityRules) {
    if (!severityRules.isValid()) {
        throw std::invalid_argument("invalid severity classification rules");
    }
    severityRules_ = severityRules;
    severityRulesConfigured_ = true;
}

const SeverityRules& AlertManager::severityRules() const noexcept {
    return severityRules_;
}

AlertSeverity AlertManager::classifySeverity(
    const TelemetryRecord& record,
    DetectionStatus status,
    const SensorConfig& configuration) {
    return classifySeverity(
        record, status, configuration, configuration.severityRules());
}

AlertSeverity AlertManager::classifySeverity(
    const TelemetryRecord& record,
    DetectionStatus status,
    const SensorConfig& configuration,
    const SeverityRules& rules) {
    if (!rules.isValid()) {
        throw std::invalid_argument("invalid severity classification rules");
    }
    if (status == DetectionStatus::NORMAL) {
        return AlertSeverity::INFO;
    }
    if (status != DetectionStatus::BELOW_MINIMUM
        && status != DetectionStatus::ABOVE_MAXIMUM) {
        throw std::invalid_argument("unknown anomaly status");
    }

    const double minimum = configuration.minimumThreshold();
    const double maximum = configuration.maximumThreshold();
    const double deviation = status == DetectionStatus::BELOW_MINIMUM
        ? minimum - record.value()
        : record.value() - maximum;
    double span = maximum - minimum;
    if (span == 0.0) {
        span = std::max(1.0, std::max(std::abs(minimum),
                                      std::abs(maximum)));
    }
    const double ratio = std::max(0.0, deviation) / span;

    if (ratio <= rules.infoMaximum) {
        return AlertSeverity::INFO;
    }
    if (ratio <= rules.lowMaximum) {
        return AlertSeverity::LOW;
    }
    if (ratio <= rules.mediumMaximum) {
        return AlertSeverity::MEDIUM;
    }
    if (ratio <= rules.highMaximum) {
        return AlertSeverity::HIGH;
    }
    return AlertSeverity::CRITICAL;
}

std::string AlertManager::nextAlertId() {
    const unsigned long long sequence = ++alertSequence;
    std::ostringstream id;
    id << "ALERT-" << sequence;
    return id.str();
}

Alert AlertManager::createAlertWithConfiguration(
    const TelemetryRecord& record,
    DetectionStatus status,
    const SensorConfig* configuration,
    const std::string& severity) {
    if (!record.isValid()) {
        throw std::invalid_argument("cannot create alert for invalid telemetry record");
    }
    if (status == DetectionStatus::NORMAL) {
        throw std::invalid_argument("cannot create alert for normal reading");
    }

    std::ostringstream description;
    description << "Sensor " << record.sensorId()
                << " recorded value " << formatValue(record.value());

    double minimum = 0.0;
    double maximum = 0.0;
    if (configuration != nullptr) {
        minimum = configuration->minimumThreshold();
        maximum = configuration->maximumThreshold();
    }

    if (status == DetectionStatus::BELOW_MINIMUM) {
        description << ", below the minimum threshold";
        if (configuration != nullptr) {
            description << " " << formatValue(minimum);
        }
        description << ".";
    } else if (status == DetectionStatus::ABOVE_MAXIMUM) {
        description << ", above the maximum threshold";
        if (configuration != nullptr) {
            description << " " << formatValue(maximum);
        }
        description << ".";
    } else {
        throw std::invalid_argument("unknown anomaly status");
    }

    Alert alert(nextAlertId(),
                record.sensorId(),
                record.timestamp(),
                record.sensorType(),
                record.value(),
                minimum,
                maximum,
                severity,
                description.str());
    publishAlert(alert);
    return alert;
}

Alert AlertManager::createAlert(
    const TelemetryRecord& record,
    DetectionStatus status) {
    const std::string severity =
        status == DetectionStatus::ABOVE_MAXIMUM ? "HIGH" : "MEDIUM";
    return createAlertWithConfiguration(
        record, status, nullptr, severity);
}

Alert AlertManager::createAlert(
    const TelemetryRecord& record,
    DetectionStatus status,
    const SensorConfig& configuration) {
    const AlertSeverity classified = severityRulesConfigured_
        ? classifySeverity(record, status, configuration,
                           severityRules_)
        : classifySeverity(record, status, configuration,
                           configuration.severityRules());
    const std::string severity = Alert::severityToString(classified);
    return createAlertWithConfiguration(
        record, status, &configuration, severity);
}

Alert AlertManager::createAlert(
    const TelemetryRecord& record,
    DetectionStatus status,
    const std::string& severity) {
    Alert::severityFromString(severity);
    return createAlertWithConfiguration(
        record, status, nullptr, severity);
}

Alert AlertManager::generateAlert(
    const TelemetryRecord& record,
    DetectionStatus status) {
    return createAlert(record, status);
}

Alert AlertManager::generateAlert(
    const TelemetryRecord& record,
    DetectionStatus status,
    const SensorConfig& configuration) {
    return createAlert(record, status, configuration);
}

std::optional<Alert> AlertManager::process(
    const TelemetryRecord& record,
    DetectionStatus status) {
    if (status == DetectionStatus::NORMAL) {
        return std::nullopt;
    }
    return createAlert(record, status);
}

std::optional<Alert> AlertManager::process(
    const TelemetryRecord& record,
    DetectionStatus status,
    const SensorConfig& configuration) {
    if (status == DetectionStatus::NORMAL) {
        return std::nullopt;
    }
    return createAlert(record, status, configuration);
}

std::vector<Alert> AlertManager::createAlerts(
    const std::vector<TelemetryRecord>& records,
    const ConfigurationManager& manager) {
    std::vector<Alert> generated;
    generated.reserve(records.size());
    for (const TelemetryRecord& record : records) {
        const SensorConfig* configuration =
            manager.find(record.sensorId());
        if (configuration == nullptr) {
            throw std::invalid_argument(
                "no sensor configuration found for sensor '"
                + record.sensorId() + "'");
        }
        const DetectionStatus status =
            AnomalyDetector::evaluate(record, *configuration);
        if (status != DetectionStatus::NORMAL) {
            generated.emplace_back(createAlert(record, status, *configuration));
        }
    }
    return generated;
}

void AlertManager::publishAlert(const Alert& alert) {
    alerts_.push_back(alert);
}

const std::vector<Alert>& AlertManager::alerts() const noexcept {
    return alerts_;
}

std::vector<Alert> AlertManager::getAlerts() const {
    return alerts_;
}

} // namespace aerowatch
