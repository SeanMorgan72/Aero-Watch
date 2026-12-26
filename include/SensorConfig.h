#pragma once

/**
 * @file SensorConfig.h
 * @brief Declares sensor threshold configuration and configuration management.
 *
 * Defines the per-sensor settings and indexed collection used throughout
 * telemetry loading and anomaly evaluation. It also declares JSON file and
 * stream loading interfaces for the C++ application.
 * Original author: Sean Morgan.
 */

#include <cstddef>
#include <iosfwd>
#include <string>
#include <unordered_map>
#include <vector>

#include "Alert.h"

namespace aerowatch {

class SensorConfig {
public:
    SensorConfig(std::string sensorId,
                 std::string sensorType,
                 double minimumThreshold,
                 double maximumThreshold,
                 bool enabled = true);
    SensorConfig(std::string sensorId,
                 std::string sensorType,
                 double minimumThreshold,
                 double maximumThreshold,
                 const SeverityRules& severityRules,
                 bool enabled = true);

    const std::string& sensorId() const noexcept;
    const std::string& sensorType() const noexcept;
    double minimumThreshold() const noexcept;
    double maximumThreshold() const noexcept;
    double minimum() const noexcept;
    double maximum() const noexcept;
    bool enabled() const noexcept;
    const SeverityRules& severityRules() const noexcept;
    bool isValid() const noexcept;

private:
    std::string sensorId_;
    std::string sensorType_;
    double minimumThreshold_;
    double maximumThreshold_;
    bool enabled_;
    SeverityRules severityRules_;
};

using SensorConfiguration = SensorConfig;

class ConfigurationManager {
public:
    ConfigurationManager() = default;
    explicit ConfigurationManager(std::vector<SensorConfig> configurations);

    const std::vector<SensorConfig>& configurations() const noexcept;
    std::size_t size() const noexcept;
    const SensorConfig* find(const std::string& sensorId) const noexcept;

    static ConfigurationManager load(const std::string& path);
    static ConfigurationManager loadFile(const std::string& path);
    static ConfigurationManager load(std::istream& input,
                                     const std::string& sourceName);

private:
    std::vector<SensorConfig> configurations_;
    std::unordered_map<std::string, std::size_t> index_;
};

class SensorConfigurationLoader {
public:
    static ConfigurationManager load(const std::string& path);
};

std::vector<SensorConfig> loadSensorConfigurations(const std::string& path);
std::vector<SensorConfig> loadSensorConfig(const std::string& path);

} // namespace aerowatch
