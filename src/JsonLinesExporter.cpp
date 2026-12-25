#include "JsonLinesExporter.h"

/**
 * @file JsonLinesExporter.cpp
 * @brief Implements JSON Lines serialization for telemetry records.
 *
 * Escapes JSON strings, emits valid finite telemetry objects, and tracks the
 * number of successfully exported records. It provides the C++ output adapter
 * for files and standard output.
 * Original author: Sean Morgan.
 */

#include <iomanip>
#include <limits>
#include <sstream>
#include <string>

namespace {

std::string escapeJson(const std::string& value) {
    std::ostringstream escaped;
    escaped << std::hex << std::uppercase;
    for (unsigned char character : value) {
        switch (character) {
            case '"': escaped << "\\\""; break;
            case '\\': escaped << "\\\\"; break;
            case '\b': escaped << "\\b"; break;
            case '\f': escaped << "\\f"; break;
            case '\n': escaped << "\\n"; break;
            case '\r': escaped << "\\r"; break;
            case '\t': escaped << "\\t"; break;
            default:
                if (character < 0x20) {
                    escaped << "\\u"
                            << std::setw(4) << std::setfill('0')
                            << static_cast<unsigned int>(character);
                } else {
                    escaped << static_cast<char>(character);
                }
        }
    }
    return escaped.str();
}

} // namespace

namespace aerowatch {

JsonLinesExporter::JsonLinesExporter(std::ostream& output)
    : output_(output) {}

bool JsonLinesExporter::write(const TelemetryRecord& record) {
    if (!record.isValid()) {
        return false;
    }

    output_ << "{\"sensor_id\":\""
            << escapeJson(record.sensorId())
            << "\",\"timestamp\":\""
            << escapeJson(record.timestamp())
            << "\",\"sensor_type\":\""
            << escapeJson(record.sensorType())
            << "\",\"value\":"
            << std::setprecision(std::numeric_limits<double>::max_digits10)
            << record.value()
            << "}\n";
    return output_.good();
}

bool JsonLinesExporter::exportRecord(const TelemetryRecord& record) {
    return write(record);
}

std::size_t JsonLinesExporter::writeAll(
    const std::vector<TelemetryRecord>& records) {
    std::size_t count = 0;
    for (const auto& record : records) {
        if (!write(record)) {
            break;
        }
        ++count;
    }
    output_.flush();
    return count;
}

std::size_t JsonLinesExporter::exportRecords(
    const std::vector<TelemetryRecord>& records) {
    return writeAll(records);
}

bool exportJsonLine(std::ostream& output, const TelemetryRecord& record) {
    JsonLinesExporter exporter(output);
    return exporter.write(record);
}

bool exportJsonLines(std::ostream& output,
                     const std::vector<TelemetryRecord>& records) {
    JsonLinesExporter exporter(output);
    return exporter.writeAll(records) == records.size();
}

} // namespace aerowatch
