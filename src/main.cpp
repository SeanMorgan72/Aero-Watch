#include "JsonLinesExporter.h"
#include "TelemetryRecord.h"

#include <chrono>
#include <cstddef>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct Options {
    std::size_t count = 10;
    std::string outputPath;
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

void printUsage(std::ostream& output) {
    output << "Usage: AeroWatch [generate|export|telemetry] [options]\n"
           << "Options:\n"
           << "  -o, --output, --file <path>  Write JSON Lines to a file\n"
           << "  --stdout                     Write JSON Lines to standard output\n"
           << "  -n, --count <count>          Number of telemetry records (default: 10)\n"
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
        if (argument == "-o" || argument == "--output" || argument == "--file"
            || argument == "-n" || argument == "--count") {
            if (index + 1 >= argc) {
                throw std::invalid_argument(argument + " requires a value");
            }
            const std::string value = argv[++index];
            if (argument == "-n" || argument == "--count") {
                options.count = parseCount(value);
            } else {
                options.outputPath = value == "-" ? std::string{} : value;
            }
        } else if (argument.rfind("--output=", 0) == 0
                   || argument.rfind("--file=", 0) == 0) {
            const std::size_t equals = argument.find('=');
            const std::string value = argument.substr(equals + 1);
            options.outputPath = value == "-" ? std::string{} : value;
        } else if (argument.rfind("--count=", 0) == 0) {
            const std::size_t equals = argument.find('=');
            options.count = parseCount(argument.substr(equals + 1));
        } else {
            throw std::invalid_argument("unknown argument: " + argument);
        }
    }
    return options;
}

std::vector<aerowatch::TelemetryRecord> generateTelemetry(
    std::size_t count) {
    const std::string timestamp = utcTimestamp();
    std::vector<aerowatch::TelemetryRecord> records;
    records.reserve(count);

    const char* sensorIds[] = {
        "TEMP-000001", "PRESS-000002", "VIBR-000003", "VOLT-000004"
    };
    const char* sensorTypes[] = {
        "TEMPERATURE", "PRESSURE", "VIBRATION", "VOLTAGE"
    };
    const double values[] = {24.5, 1005.0, 1.25, 12.8};

    for (std::size_t index = 0; index < count; ++index) {
        const std::size_t sensor = index % 4;
        records.emplace_back(sensorIds[sensor], timestamp,
                             sensorTypes[sensor], values[sensor]);
    }
    return records;
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        const Options options = parseOptions(argc, argv);
        const auto records = generateTelemetry(options.count);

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
