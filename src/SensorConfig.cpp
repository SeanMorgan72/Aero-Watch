#include "SensorConfig.h"

/**
 * @file SensorConfig.cpp
 * @brief Implements sensor configuration loading and indexed lookup.
 *
 * Parses JSON sensor arrays or objects, validates fields and threshold ranges,
 * rejects duplicate IDs, and builds ConfigurationManager instances for
 * telemetry processing. It provides the C++ configuration subsystem.
 * Original author: Sean Morgan.
 */

#include <nlohmann/json.hpp>

#include <cmath>
#include <fstream>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace aerowatch {
namespace {

using Json = nlohmann::json;

const std::regex sensorIdPattern(R"(^[A-Z]{3,5}-[0-9]{6}$)");

bool validSensorType(const std::string& sensorType) {
    return sensorType == "TEMPERATURE"
        || sensorType == "PRESSURE"
        || sensorType == "VIBRATION"
        || sensorType == "VOLTAGE";
}

const Json* thresholdField(const Json& json,
                           const std::vector<const char*>& names) {
    for (const char* name : names) {
        if (json.contains(name)) {
            return &json.at(name);
        }
    }
    return nullptr;
}

std::string malformedJsonError(const std::string& source,
                               const Json::exception& error) {
    std::ostringstream message;
    message << "malformed sensor configuration JSON";
    if (!source.empty()) {
        message << " in '" << source << "'";
    }
    message << ": " << error.what();
    return message.str();
}

std::vector<std::string> missingFields(const Json& json) {
    std::vector<std::string> missing;
    if (!json.contains("sensor_id")) {
        missing.emplace_back("sensor_id");
    }
    if (!json.contains("sensor_type")) {
        missing.emplace_back("sensor_type");
    }
    static const std::vector<const char*> minimumNames = {
        "min_threshold", "minimum_threshold",
        "minimumThreshold", "minimum", "min"
    };
    static const std::vector<const char*> maximumNames = {
        "max_threshold", "maximum_threshold",
        "maximumThreshold", "maximum", "max"
    };
    if (!thresholdField(json, minimumNames)) {
        missing.emplace_back("min_threshold");
    }
    if (!thresholdField(json, maximumNames)) {
        missing.emplace_back("max_threshold");
    }
    return missing;
}

std::string joinMissing(const std::vector<std::string>& missing) {
    std::ostringstream message;
    for (std::size_t index = 0; index < missing.size(); ++index) {
        if (index != 0) {
            message << ", ";
        }
        message << missing[index];
    }
    return message.str();
}

double parseFiniteNumber(const Json& json,
                         const std::string& fieldName,
                         const std::string& location) {
    if (!json.is_number() || json.is_boolean()) {
        throw std::invalid_argument(
            "invalid sensor configuration at " + location + ": '"
            + fieldName + "' must be a finite number");
    }
    double value = 0.0;
    try {
        value = json.get<double>();
    } catch (const Json::exception&) {
        throw std::invalid_argument(
            "invalid sensor configuration at " + location + ": '"
            + fieldName + "' must be a finite number");
    }
    if (!std::isfinite(value)) {
        throw std::invalid_argument(
            "invalid sensor configuration at " + location + ": '"
            + fieldName + "' must be a finite number");
    }
    return value;
}

SeverityRules parseSeverityRules(const Json& json,
                                 const std::string& location) {
    SeverityRules rules;
    if (!json.is_object()) {
        throw std::invalid_argument(
            "invalid sensor configuration at " + location
            + ": 'severity_rules' must be a JSON object");
    }

    const struct {
        const char* name;
        double* destination;
    } fields[] = {
        {"info_maximum", &rules.infoMaximum},
        {"low_maximum", &rules.lowMaximum},
        {"medium_maximum", &rules.mediumMaximum},
        {"high_maximum", &rules.highMaximum},
    };

    for (const auto& field : fields) {
        if (!json.contains(field.name)) {
            continue;
        }
        const double value = parseFiniteNumber(
            json[field.name], field.name,
            location + ".severity_rules");
        if (value < 0.0) {
            throw std::invalid_argument(
                "invalid sensor configuration at " + location
                + ".severity_rules: '" + field.name
                + "' must be a non-negative number");
        }
        *field.destination = value;
    }

    if (!rules.isValid()) {
        throw std::invalid_argument(
            "invalid sensor configuration at " + location
            + ".severity_rules: thresholds must satisfy "
            "0 <= info_maximum < low_maximum < medium_maximum < high_maximum");
    }
    return rules;
}

SensorConfig parseSensor(const Json& json,
                         const std::string& location,
                         const std::string& source) {
    if (!json.is_object()) {
        throw std::invalid_argument(
            "invalid sensor configuration at " + location
            + ": sensor entry must be a JSON object");
    }

    const std::vector<std::string> missing = missingFields(json);
    if (!missing.empty()) {
        throw std::invalid_argument(
            "invalid sensor configuration at " + location
            + ": missing required field(s): " + joinMissing(missing));
    }

    if (!json["sensor_id"].is_string()) {
        throw std::invalid_argument(
            "invalid sensor configuration at " + location
            + ": 'sensor_id' must be a string");
    }
    const std::string sensorId = json["sensor_id"].get<std::string>();
    if (!std::regex_match(sensorId, sensorIdPattern)) {
        throw std::invalid_argument(
            "invalid sensor configuration at " + location
            + ": 'sensor_id' must use format AAA-000000");
    }

    if (!json["sensor_type"].is_string()) {
        throw std::invalid_argument(
            "invalid sensor configuration at " + location
            + ": 'sensor_type' must be a string");
    }
    const std::string sensorType = json["sensor_type"].get<std::string>();
    if (!validSensorType(sensorType)) {
        throw std::invalid_argument(
            "invalid sensor configuration at " + location
            + ": unknown sensor_type '" + sensorType
            + "'; expected TEMPERATURE, PRESSURE, VIBRATION, or VOLTAGE");
    }

    static const std::vector<const char*> minimumNames = {
        "min_threshold", "minimum_threshold",
        "minimumThreshold", "minimum", "min"
    };
    static const std::vector<const char*> maximumNames = {
        "max_threshold", "maximum_threshold",
        "maximumThreshold", "maximum", "max"
    };
    const Json* minimumJson = thresholdField(json, minimumNames);
    const Json* maximumJson = thresholdField(json, maximumNames);
    const double minimum = parseFiniteNumber(
        *minimumJson, "min_threshold", location);
    const double maximum = parseFiniteNumber(
        *maximumJson, "max_threshold", location);

    if (minimum > maximum) {
        std::ostringstream message;
        message << "invalid sensor configuration at " << location
                << ": minimum threshold " << minimum
                << " exceeds maximum threshold " << maximum
                << " for sensor '" << sensorId << "'";
        throw std::invalid_argument(message.str());
    }

    bool enabled = true;
    if (json.contains("enabled")) {
        const Json& enabledJson = json["enabled"];
        if (!enabledJson.is_boolean()) {
            throw std::invalid_argument(
                "invalid sensor configuration at " + location
                + ": 'enabled' must be a boolean");
        }
        enabled = enabledJson.get<bool>();
    }

    SeverityRules severityRules;
    if (json.contains("severity_rules")) {
        severityRules = parseSeverityRules(
            json["severity_rules"], location);
    }

    (void)source;
    return SensorConfig(
        sensorId, sensorType, minimum, maximum,
        severityRules, enabled);
}

ConfigurationManager parseConfigurations(const Json& json,
                                         const std::string& source) {
    const Json* entries = nullptr;
    Json singleEntry;
    if (json.is_array()) {
        entries = &json;
    } else if (json.is_object()) {
        if (json.contains("sensor_id")) {
            singleEntry = Json::array({json});
            entries = &singleEntry;
        } else if (!json.contains("sensors")) {
            throw std::invalid_argument(
                "invalid sensor configuration in '" + source
                + "': root object must contain a 'sensors' array");
        } else if (!json["sensors"].is_array()) {
            throw std::invalid_argument(
                "invalid sensor configuration in '" + source
                + "': 'sensors' must be a JSON array");
        } else {
            entries = &json["sensors"];
        }
    } else {
        throw std::invalid_argument(
            "invalid sensor configuration in '" + source
            + "': root must be a JSON array or an object containing 'sensors'");
    }
    if (entries->empty()) {
        throw std::invalid_argument(
            "invalid sensor configuration in '" + source
            + "': at least one sensor entry is required");
    }

    std::vector<SensorConfig> configurations;
    configurations.reserve(entries->size());
    std::unordered_set<std::string> identifiers;
    for (std::size_t index = 0; index < entries->size(); ++index) {
        const std::string location = "sensors[" + std::to_string(index) + "]";
        SensorConfig config = parseSensor((*entries)[index], location, source);
        if (!identifiers.insert(config.sensorId()).second) {
            throw std::invalid_argument(
                "invalid sensor configuration in '" + source
                + "': duplicate sensor identifier '" + config.sensorId()
                + "' at " + location
                + "; each sensor_id must be unique");
        }
        configurations.emplace_back(std::move(config));
    }
    return ConfigurationManager(std::move(configurations));
}

} // namespace

SensorConfig::SensorConfig(std::string sensorId,
                           std::string sensorType,
                           double minimumThreshold,
                           double maximumThreshold,
                           bool enabled)
    : SensorConfig(std::move(sensorId),
                   std::move(sensorType),
                   minimumThreshold,
                   maximumThreshold,
                   SeverityRules {},
                   enabled) {}

SensorConfig::SensorConfig(std::string sensorId,
                           std::string sensorType,
                           double minimumThreshold,
                           double maximumThreshold,
                           const SeverityRules& severityRules,
                           bool enabled)
    : sensorId_(std::move(sensorId)),
      sensorType_(std::move(sensorType)),
      minimumThreshold_(minimumThreshold),
      maximumThreshold_(maximumThreshold),
      enabled_(enabled),
      severityRules_(severityRules) {}

const std::string& SensorConfig::sensorId() const noexcept {
    return sensorId_;
}

const std::string& SensorConfig::sensorType() const noexcept {
    return sensorType_;
}
double SensorConfig::minimumThreshold() const noexcept {
    return minimumThreshold_;
}
double SensorConfig::maximumThreshold() const noexcept {
    return maximumThreshold_;
}
double SensorConfig::minimum() const noexcept {
    return minimumThreshold_;
}
double SensorConfig::maximum() const noexcept {
    return maximumThreshold_;
}
bool SensorConfig::enabled() const noexcept {
    return enabled_;
}
const SeverityRules& SensorConfig::severityRules() const noexcept {
    return severityRules_;
}
bool SensorConfig::isValid() const noexcept {
    return std::regex_match(sensorId_, sensorIdPattern)
        && validSensorType(sensorType_)
        && std::isfinite(minimumThreshold_)
        && std::isfinite(maximumThreshold_)
        && minimumThreshold_ <= maximumThreshold_
        && severityRules_.isValid();
}

ConfigurationManager::ConfigurationManager(
    std::vector<SensorConfig> configurations)
    : configurations_(std::move(configurations)) {
    for (std::size_t index = 0; index < configurations_.size(); ++index) {
        index_.emplace(configurations_[index].sensorId(), index);
    }
}

const std::vector<SensorConfig>& ConfigurationManager::configurations()
    const noexcept {
    return configurations_;
}
std::size_t ConfigurationManager::size() const noexcept {
    return configurations_.size();
}
const SensorConfig* ConfigurationManager::find(
    const std::string& sensorId) const noexcept {
    const auto found = index_.find(sensorId);
    if (found == index_.end()) {
        return nullptr;
    }
    return &configurations_[found->second];
}

ConfigurationManager ConfigurationManager::load(
    const std::string& path) {
    return loadFile(path);
}

ConfigurationManager ConfigurationManager::loadFile(
    const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error(
            "unable to open sensor configuration file '" + path + "'");
    }
    return load(input, path);
}

ConfigurationManager ConfigurationManager::load(
    std::istream& input, const std::string& sourceName) {
    Json json;
    try {
        input >> json;
    } catch (const Json::exception& error) {
        throw std::invalid_argument(
            malformedJsonError(sourceName, error));
    }
    if (input.bad()) {
        throw std::runtime_error(
            "failed while reading sensor configuration"
            + (sourceName.empty()
                ? std::string{}
                : " '" + sourceName + "'"));
    }
    return parseConfigurations(json, sourceName.empty() ? "input" : sourceName);
}

ConfigurationManager SensorConfigurationLoader::load(
    const std::string& path) {
    return ConfigurationManager::loadFile(path);
}

std::vector<SensorConfig> loadSensorConfigurations(
    const std::string& path) {
    return ConfigurationManager::loadFile(path).configurations();
}

std::vector<SensorConfig> loadSensorConfig(
    const std::string& path) {
    return loadSensorConfigurations(path);
}

} // namespace aerowatch
