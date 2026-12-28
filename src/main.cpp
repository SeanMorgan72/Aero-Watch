#include "JsonLinesExporter.h"
#include "JsonLinesReader.h"
#include "AlertManager.h"
#include "AnomalyDetector.h"
#include "DiagnosticSummary.h"
#include "SensorConfig.h"
#include "TelemetryRecord.h"
#include "TelemetryRepository.h"
#include "HistoricalRetrieval.h"

/**
 * @file main.cpp
 * @brief Implements the AeroWatch command-line application entry point.
 *
 * Parses command options, generates or ingests telemetry, applies sensor
 * configuration, and writes JSON Lines to files or standard output. This file
 * integrates the C++ core components and is built as the AeroWatch executable.
 * Original author: Sean Morgan.
 */

#include <chrono>
#include <cstddef>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <optional>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include <array>
#include <algorithm>
#include <cmath>
#include <climits>
#include <cctype>

namespace {

struct Options {
    std::size_t count = 10;
    std::string outputPath;
    std::string inputPath;
    std::string sensorConfigPath;
    std::string telemetrySensorId;
    bool retrieveAlerts = false;
    bool ingest = false;
    bool persist = false;
    double anomalyRate = 0.15;
    std::optional<unsigned int> seed;
    std::array<std::pair<double, double>, 4> thresholds
        {std::make_pair(20.0, 30.0),
         std::make_pair(980.0, 1020.0),
         std::make_pair(0.2, 4.0),
         std::make_pair(11.8, 14.2)};
};

std::string utcTimestamp() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t seconds =
        std::chrono::system_clock::to_time_t(now);
    std::tm utc {};
#if defined(_WIN32)
    gmtime_s(&utc, &seconds);
#else
    gmtime_r(&seconds, &utc);
#endif

    std::ostringstream timestamp;
    timestamp << std::put_time(&utc, "%Y-%m-%dT%H:%M:%SZ");
    return timestamp.str();
}

std::size_t parseCount(const std::string& value) {
    std::size_t consumed = 0;
    unsigned long long count = 0;
    try {
        count = std::stoull(value, &consumed);
    } catch (...) {
        throw std::invalid_argument("--count must be a positive integer");
    }
    if (consumed != value.size() || count == 0) {
        throw std::invalid_argument("--count must be a positive integer");
    }
    return static_cast<std::size_t>(count);
}

double parseAnomalyRate(const std::string& value) {
        std::size_t consumed = 0;
        double rate = 0.0;
        try {
            rate = std::stod(value, &consumed);
        } catch (...) {
            throw std::invalid_argument("--anomaly-rate must be between 0.0 and 1.0");
        }
        if (consumed != value.size() || !std::isfinite(rate)
            || rate < 0.0 || rate > 1.0) {
            throw std::invalid_argument("--anomaly-rate must be between 0.0 and 1.0");
        }
        return rate;
}

unsigned int parseSeed(const std::string& value) {
        std::size_t consumed = 0;
        unsigned long long seed = 0;
        try {
            seed = std::stoull(value, &consumed);
        } catch (...) {
            throw std::invalid_argument("--seed must be a non-negative integer");
        }
        if (consumed != value.size() || seed > UINT_MAX) {
            throw std::invalid_argument("--seed must be a non-negative integer");
        }
        return static_cast<unsigned int>(seed);
}

std::pair<double, double> parseThreshold(const std::string& value) {
        const std::size_t comma = value.find(',');
        if (comma == std::string::npos || value.find(',', comma + 1) != std::string::npos) {
            throw std::invalid_argument("threshold must use LOW,HIGH");
        }
        std::size_t consumedLow = 0;
        std::size_t consumedHigh = 0;
        double low = 0.0;
        double high = 0.0;
        try {
            low = std::stod(value.substr(0, comma), &consumedLow);
            high = std::stod(value.substr(comma + 1), &consumedHigh);
        } catch (...) {
            throw std::invalid_argument("threshold must use LOW,HIGH");
        }
        if (consumedLow != comma || consumedHigh != value.size() - comma - 1
            || !std::isfinite(low) || !std::isfinite(high) || !(low < high)) {
            throw std::invalid_argument("threshold values must be finite and low must be less than high");
        }
        return {low, high};
}

std::size_t sensorIndex(const std::string& name) {
        if (name == "TEMPERATURE") return 0;
        if (name == "PRESSURE") return 1;
        if (name == "VIBRATION") return 2;
        if (name == "VOLTAGE") return 3;
        throw std::invalid_argument("unknown sensor threshold type: " + name);
}

void printLiveAlert(const aerowatch::Alert& alert,
                    aerowatch::DetectionStatus status,
                    std::ostream& output) {
    output << "[ALERT] "
           << "sensor_id=" << alert.sensorId()
           << " | recorded_value=" << std::setprecision(12)
           << alert.recordedValue()
           << " | detection_status="
           << aerowatch::AnomalyDetector::toString(status)
           << " | severity=" << alert.severity()
           << " | alert_id=" << alert.alertId()
           << '\n';
    output.flush();
}

void printUsage(std::ostream& output) {
    output << "Usage: AeroWatch [generate|export|telemetry|ingest|query] [options]\n"
           << "Options:\n"
           << "  -o, --output, --file <path>  Write JSON Lines to a file\n"
           << "  -i, --input <path>           Read JSON Lines from a file (- for stdin)\n"
           << "  --stdout                     Write JSON Lines to standard output\n"
           << "  -n, --count <count>          Number of telemetry records (default: 10)\n"
           << "  --anomaly-rate <rate>        Fraction of mixed readings that are anomalous (0.0-1.0)\n"
           << "  --seed <seed>                Seed for repeatable generated readings\n"
           << "  --threshold <TYPE=LOW,HIGH>  Set a sensor threshold (repeatable)\n"
           << "  --config <path>              Load sensor configuration from JSON\n"
           << "  --persist                    Store valid telemetry in MySQL\n"
           << "  --telemetry-sensor <sensor_id> Retrieve historical telemetry for a sensor (JSON)\n"
           << "  --alerts                     Retrieve historical alerts (JSON)\n"
           << "  -h, --help                   Show this help\n";
}

Options parseOptions(int argc, char* argv[]) {
    Options options;
    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];
        if (argument == "-h" || argument == "--help") {
            printUsage(std::cout);
            std::exit(0);
        }
        if (argument == "generate" || argument == "export"
            || argument == "telemetry" || argument == "--stdout") {
            continue;
        }
        if (argument == "ingest") {
            options.ingest = true;
            continue;
        }
        if (argument == "--persist") {
            options.persist = true;
            continue;
        }
        if (argument == "--alerts") {
            options.retrieveAlerts = true;
            continue;
        }
        if (argument == "query") {
            continue;
        }
        if (argument == "-o" || argument == "--output" || argument == "--file"
            || argument == "-i" || argument == "--input"
            || argument == "-n" || argument == "--count"
            || argument == "--anomaly-rate" || argument == "--seed"
            || argument == "--threshold" || argument == "--config"
            || argument == "--telemetry-sensor") {
            if (index + 1 >= argc) {
                throw std::invalid_argument(argument + " requires a value");
            }
            const std::string value = argv[++index];
            if (argument == "-n" || argument == "--count") {
                options.count = parseCount(value);
            } else if (argument == "--anomaly-rate") {
                options.anomalyRate = parseAnomalyRate(value);
            } else if (argument == "--seed") {
                options.seed = parseSeed(value);
            } else if (argument == "--threshold") {
                const std::size_t equals = value.find('=');
                if (equals == std::string::npos) {
                    throw std::invalid_argument("threshold must use TYPE=LOW,HIGH");
                }
                std::string sensor = value.substr(0, equals);
                std::transform(sensor.begin(), sensor.end(), sensor.begin(), ::toupper);
                options.thresholds[sensorIndex(sensor)] =
                    parseThreshold(value.substr(equals + 1));
            } else if (argument == "--config") {
                options.sensorConfigPath = value;
            } else if (argument == "--telemetry-sensor") {
                options.telemetrySensorId = value;
            } else if (argument == "-i" || argument == "--input") {
                options.inputPath = value == "-" ? std::string{} : value;
            } else {
                options.outputPath = value == "-" ? std::string{} : value;
            }
        } else if (argument.rfind("--output=", 0) == 0
                   || argument.rfind("--file=", 0) == 0) {
            const std::size_t equals = argument.find('=');
            const std::string value = argument.substr(equals + 1);
            options.outputPath = value == "-" ? std::string{} : value;
        } else if (argument.rfind("--input=", 0) == 0) {
            const std::size_t equals = argument.find('=');
            const std::string value = argument.substr(equals + 1);
            options.inputPath = value == "-" ? std::string{} : value;
        } else if (argument.rfind("--count=", 0) == 0) {
            const std::size_t equals = argument.find('=');
            options.count = parseCount(argument.substr(equals + 1));
        } else if (argument.rfind("--anomaly-rate=", 0) == 0) {
            const std::size_t equals = argument.find('=');
            options.anomalyRate = parseAnomalyRate(argument.substr(equals + 1));
        } else if (argument.rfind("--seed=", 0) == 0) {
            const std::size_t equals = argument.find('=');
            options.seed = parseSeed(argument.substr(equals + 1));
        } else if (argument.rfind("--config=", 0) == 0) {
            const std::size_t equals = argument.find('=');
            options.sensorConfigPath = argument.substr(equals + 1);
        } else if (argument.rfind("--telemetry-sensor=", 0) == 0) {
            const std::size_t equals = argument.find('=');
            options.telemetrySensorId = argument.substr(equals + 1);
        } else if (argument.rfind("--threshold=", 0) == 0) {
            const std::string value = argument.substr(argument.find('=') + 1);
            const std::size_t equals = value.find('=');
            if (equals == std::string::npos) {
                throw std::invalid_argument("threshold must use TYPE=LOW,HIGH");
            }
            std::string sensor = value.substr(0, equals);
            std::transform(sensor.begin(), sensor.end(), sensor.begin(), ::toupper);
            options.thresholds[sensorIndex(sensor)] =
                parseThreshold(value.substr(equals + 1));
        } else {
            throw std::invalid_argument("unknown argument: " + argument);
        }
    }
    return options;
}

std::vector<aerowatch::TelemetryRecord> generateTelemetry(
    const Options& options) {
    const std::string timestamp = utcTimestamp();
    std::vector<aerowatch::TelemetryRecord> records;
    records.reserve(options.count);

    const char* sensorIds[] = {
        "TEMP-000001", "PRESS-000002", "VIBR-000003", "VOLT-000004"
    };
    const char* sensorTypes[] = {
        "TEMPERATURE", "PRESSURE", "VIBRATION", "VOLTAGE"
    };
    std::mt19937 random(options.seed.value_or(
        static_cast<unsigned int>(std::random_device{}())));
    std::uniform_real_distribution<double> probability(0.0, 1.0);
    const double noise[] = {0.6, 2.5, 0.25, 0.08};

    for (std::size_t index = 0; index < options.count; ++index) {
        const std::size_t sensor = index % 4;
        const double low = options.thresholds[sensor].first;
        const double high = options.thresholds[sensor].second;
        double value = 0.0;
        if (probability(random) < options.anomalyRate) {
            const double span = high - low;
            if (sensor == 2) {
                std::uniform_real_distribution<double> abnormal(high * 1.25, high * 2.0);
                value = abnormal(random);
            } else if (probability(random) < 0.5) {
                std::uniform_real_distribution<double> abnormal(
                    low - span * 0.25, low - span * 0.05);
                value = abnormal(random);
            } else {
                std::uniform_real_distribution<double> abnormal(
                    high + span * 0.05, high + span * 0.25);
                value = abnormal(random);
            }
            std::normal_distribution<double> anomalyNoise(0.0, noise[sensor]);
            value += anomalyNoise(random);
            const double margin = std::max((high - low) * 0.01, 0.001);
            if (value <= low) {
                value = std::min(value, low - margin);
            } else if (value >= high) {
                value = std::max(value, high + margin);
            } else {
                value = (low - value <= value - high)
                    ? low - margin : high + margin;
            }
        } else {
            const double midpoint = (low + high) / 2.0;
            std::normal_distribution<double> normal(midpoint, (high - low) * 0.12);
            value = std::clamp(normal(random), low, high);
            std::normal_distribution<double> normalNoise(0.0, noise[sensor]);
            value = std::clamp(value + normalNoise(random), low, high);
        }
        records.emplace_back(sensorIds[sensor], timestamp,
                             sensorTypes[sensor], value);
    }
    return records;
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        Options options = parseOptions(argc, argv);

        if (!options.telemetrySensorId.empty() || options.retrieveAlerts) {
            aerowatch::MySqlTelemetryRepository repository(
                aerowatch::MySqlConfig::fromEnvironment());
            if (!repository.initialize()) {
                throw std::runtime_error(
                    "database initialization failed: " + repository.lastError());
            }
            if (!options.telemetrySensorId.empty()) {
                std::vector<aerowatch::TelemetryRecord> records;
                if (!repository.retrieveTelemetryBySensorId(
                        options.telemetrySensorId, records)) {
                    std::cout << aerowatch::queryErrorToJson(repository.lastError())
                              << '\n';
                    return 2;
                }
                std::cout << aerowatch::telemetryQueryResultToJson(records)
                          << '\n';
            }
            if (options.retrieveAlerts) {
                std::vector<aerowatch::Alert> alerts;
                if (!repository.retrieveAllAlerts(alerts)) {
                    std::cout << aerowatch::queryErrorToJson(repository.lastError())
                              << '\n';
                    return 2;
                }
                std::cout << aerowatch::alertQueryResultToJson(alerts) << '\n';
            }
            return 0;
        }

        aerowatch::ConfigurationManager configurations;
        if (!options.sensorConfigPath.empty()) {
            configurations =
                aerowatch::ConfigurationManager::loadFile(
                    options.sensorConfigPath);
            for (const aerowatch::SensorConfig& config
                 : configurations.configurations()) {
                if (!config.enabled()) {
                    continue;
                }
                try {
                    options.thresholds[
                        sensorIndex(config.sensorType())] =
                        {config.minimumThreshold(), config.maximumThreshold()};
                } catch (const std::invalid_argument&) {
                    throw std::invalid_argument(
                        "sensor configuration for sensor '" + config.sensorId()
                        + "' has unsupported sensor_type '"
                        + config.sensorType() + "'");
                }
            }
        }

        if (options.ingest) {
            std::vector<aerowatch::TelemetryRecord> records;
            aerowatch::AlertManager alertManager;
            aerowatch::DiagnosticSummary summary;
            std::ifstream fileInput;
            std::istream& input = [&]() -> std::istream& {
                if (!options.inputPath.empty()) {
                    fileInput.open(options.inputPath);
                    if (!fileInput) {
                        throw std::runtime_error("unable to open input file: "
                                                 + options.inputPath);
                    }
                    return fileInput;
                }
                return std::cin;
            }();
            aerowatch::JsonLinesReader reader(input, std::cerr);
            aerowatch::TelemetryRecord record("", "", "", 0.0);
            while (reader.read(record)) {
                records.push_back(record);

                const aerowatch::SensorConfig* configured =
                    configurations.find(record.sensorId());
                aerowatch::DetectionStatus status =
                    aerowatch::DetectionStatus::NORMAL;
                if (configured != nullptr && configured->enabled()) {
                    status = aerowatch::AnomalyDetector::evaluate(
                        record, *configured);
                } else if (configured == nullptr) {
                    try {
                        const std::size_t index = sensorIndex(record.sensorType());
                        aerowatch::SensorConfig fallback(
                            record.sensorId(), record.sensorType(),
                            options.thresholds[index].first,
                            options.thresholds[index].second);
                        status = aerowatch::AnomalyDetector::evaluate(
                            record, fallback);
                        if (status != aerowatch::DetectionStatus::NORMAL) {
                            const aerowatch::Alert alert =
                                alertManager.createAlert(record, status, fallback);
                            printLiveAlert(alert, status, std::cerr);
                        }
                    } catch (const std::invalid_argument&) {
                        // Sensor type has already been validated by JsonLinesReader.
                    }
                }

                if (configured != nullptr && configured->enabled()
                    && status != aerowatch::DetectionStatus::NORMAL) {
                    const aerowatch::Alert alert =
                        alertManager.createAlert(record, status, *configured);
                    printLiveAlert(alert, status, std::cerr);
                }

                summary.record(record.sensorId(), record.value(), status);
                if (status != aerowatch::DetectionStatus::NORMAL) {
                    summary.print(std::cerr, false);
                }
                record = aerowatch::TelemetryRecord("", "", "", 0.0);
            }
            summary.print(std::cerr, true);

            if (options.persist) {
                aerowatch::MySqlTelemetryRepository repository(
                    aerowatch::MySqlConfig::fromEnvironment());
                if (!repository.initialize()) {
                    throw std::runtime_error(
                        "database initialization failed: "
                        + repository.lastError());
                }
                if (!repository.storeAll(records)) {
                    throw std::runtime_error(
                        "database persistence failed: "
                        + repository.lastError());
                }
                if (!repository.storeAllAlerts(alertManager.alerts())) {
                    throw std::runtime_error(
                        "database alert persistence failed: "
                        + repository.lastError());
                }
            }

            if (!options.outputPath.empty()) {
                std::ofstream output(options.outputPath,
                                     std::ios::out | std::ios::trunc);
                if (!output) {
                    throw std::runtime_error("unable to open output file: "
                                             + options.outputPath);
                }
                aerowatch::JsonLinesExporter exporter(output);
                exporter.writeAll(records);
            } else {
                aerowatch::JsonLinesExporter exporter(std::cout);
                exporter.writeAll(records);
            }
            return 0;
        }

        const auto records = generateTelemetry(options);

        aerowatch::AlertManager alertManager;
        aerowatch::DiagnosticSummary summary;
        aerowatch::ConfigurationManager generatedConfigurations;
        std::vector<aerowatch::SensorConfig> generatedConfigs;
        const char* sensorIds[] = {
            "TEMP-000001", "PRESS-000002", "VIBR-000003", "VOLT-000004"
        };
        const char* sensorTypes[] = {
            "TEMPERATURE", "PRESSURE", "VIBRATION", "VOLTAGE"
        };
        for (std::size_t index = 0; index < 4; ++index) {
            generatedConfigs.emplace_back(
                sensorIds[index], sensorTypes[index],
                options.thresholds[index].first,
                options.thresholds[index].second);
        }
        generatedConfigurations =
            aerowatch::ConfigurationManager(generatedConfigs);

        for (const aerowatch::TelemetryRecord& record : records) {
            const aerowatch::SensorConfig* configuration =
                generatedConfigurations.find(record.sensorId());
            if (configuration == nullptr) {
                continue;
            }
            const aerowatch::DetectionStatus status =
                aerowatch::AnomalyDetector::evaluate(record, *configuration);
            summary.record(record.sensorId(), record.value(), status);
            if (status != aerowatch::DetectionStatus::NORMAL) {
                const aerowatch::Alert alert =
                    alertManager.createAlert(record, status, *configuration);
                printLiveAlert(alert, status, std::cerr);
                summary.print(std::cerr, false);
            }
        }
        summary.print(std::cerr, true);

        if (options.persist) {
            aerowatch::MySqlTelemetryRepository repository(
                aerowatch::MySqlConfig::fromEnvironment());
            if (!repository.initialize()) {
                throw std::runtime_error(
                    "database initialization failed: "
                    + repository.lastError());
            }
            if (!repository.storeAll(records)) {
                throw std::runtime_error(
                    "database persistence failed: "
                    + repository.lastError());
            }
            if (!repository.storeAllAlerts(alertManager.alerts())) {
                throw std::runtime_error(
                    "database alert persistence failed: "
                    + repository.lastError());
            }
        }

        if (options.outputPath.empty()) {
            aerowatch::JsonLinesExporter exporter(std::cout);
            if (exporter.writeAll(records) != records.size()) {
                throw std::runtime_error("failed to write telemetry to stdout");
            }
            return 0;
        }

        std::ofstream output(options.outputPath,
                             std::ios::out | std::ios::trunc);
        if (!output) {
            throw std::runtime_error("unable to open output file: "
                                     + options.outputPath);
        }
        aerowatch::JsonLinesExporter exporter(output);
        if (exporter.writeAll(records) != records.size()) {
            throw std::runtime_error("failed to write telemetry file: "
                                     + options.outputPath);
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 2;
    }
}
