#include "JsonLinesReader.h"

/**
 * @file JsonLinesReader.cpp
 * @brief Implements JSON Lines parsing and resilient telemetry ingestion.
 *
 * Parses and validates each input line, reports line-specific errors, and
 * returns valid TelemetryRecord objects while allowing subsequent records to
 * continue. It is the C++ input adapter used by the application entry point.
 * Original author: Sean Morgan.
 */

#include <nlohmann/json.hpp>

#include <cmath>
#include <regex>
#include <sstream>
#include <utility>

namespace {

using Json = nlohmann::json;

const std::regex sensorIdPattern(R"(^[A-Z]{3,5}-[0-9]{6}$)");
const std::regex timestampPattern(
    R"(^([0-9]{4})-([0-9]{2})-([0-9]{2})T([0-9]{2}):([0-9]{2}):([0-9]{2})(\.[0-9]+)?(?:Z|[+-][0-9]{2}:[0-9]{2})$)");

bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

bool validTimestamp(const std::string& timestamp) {
    std::smatch match;
    if (!std::regex_match(timestamp, match, timestampPattern)) {
        return false;
    }

    const int year = std::stoi(match[1].str());
    const int month = std::stoi(match[2].str());
    const int day = std::stoi(match[3].str());
    const int hour = std::stoi(match[4].str());
    const int minute = std::stoi(match[5].str());
    const int second = std::stoi(match[6].str());

    if (month < 1 || month > 12 || hour > 23 || minute > 59 || second > 59) {
        return false;
    }

    static const int daysInMonth[] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    int maximumDay = daysInMonth[month - 1];
    if (month == 2 && isLeapYear(year)) {
        maximumDay = 29;
    }
    if (day < 1 || day > maximumDay) {
        return false;
    }

    if (timestamp.back() != 'Z') {
        const std::string::size_type sign =
            timestamp.find_first_of("+-", timestamp.find('T') + 1);
        if (sign != std::string::npos) {
            const std::string offset = timestamp.substr(sign + 1);
            if (offset.size() == 5) {
                const int offsetHour = std::stoi(offset.substr(0, 2));
                const int offsetMinute = std::stoi(offset.substr(3, 2));
                if (offsetHour > 14 || offsetMinute > 59
                    || (offsetHour == 14 && offsetMinute != 0)) {
                    return false;
                }
            }
        }
    }
    return true;
}

bool parseRecord(const std::string& line,
                 aerowatch::TelemetryRecord& record,
                 std::string& error) {
    Json json;
    try {
        json = Json::parse(line);
    } catch (const Json::out_of_range& outOfRange) {
        if (outOfRange.id == 406) {
            error = "invalid value: value must be a finite number";
            return false;
        }
        error = "invalid JSON";
        return false;
    } catch (const Json::exception&) {
        error = "invalid JSON";
        return false;
    }

    if (!json.is_object()) {
        error = "telemetry record must be a JSON object";
        return false;
    }

    static const char* requiredFields[] = {
        "sensor_id", "timestamp", "sensor_type", "value"
    };
    std::vector<std::string> missing;
    for (const char* field : requiredFields) {
        if (!json.contains(field)) {
            missing.emplace_back(field);
        }
    }
    if (!missing.empty()) {
        std::ostringstream message;
        message << "missing required field(s): ";
        for (std::size_t index = 0; index < missing.size(); ++index) {
            if (index != 0) message << ", ";
            message << missing[index];
        }
        error = message.str();
        return false;
    }

    if (!json["sensor_id"].is_string()) {
        error = "invalid sensor_id: expected a string";
        return false;
    }
    const std::string sensorId = json["sensor_id"].get<std::string>();
    if (sensorId.empty()) {
        error = "invalid sensor_id: field must not be empty";
        return false;
    }
    if (!std::regex_match(sensorId, sensorIdPattern)) {
        error = "invalid sensor_id: expected format AAA-000000";
        return false;
    }

    if (!json["timestamp"].is_string()) {
        error = "invalid timestamp: expected a string";
        return false;
    }
    const std::string timestamp = json["timestamp"].get<std::string>();
    if (timestamp.empty()) {
        error = "invalid timestamp: field must not be empty";
        return false;
    }
    if (!validTimestamp(timestamp)) {
        error = "invalid timestamp: expected an ISO 8601 date-time";
        return false;
    }

    if (!json["sensor_type"].is_string()) {
        error = "invalid sensor_type: expected a string";
        return false;
    }
    const std::string sensorType = json["sensor_type"].get<std::string>();
    if (sensorType.empty()) {
        error = "invalid sensor_type: field must not be empty";
        return false;
    }
    if (sensorType != "TEMPERATURE" && sensorType != "PRESSURE"
        && sensorType != "VIBRATION" && sensorType != "VOLTAGE") {
        error = "unknown sensor_type: expected TEMPERATURE, PRESSURE, VIBRATION, or VOLTAGE";
        return false;
    }

    const Json& valueJson = json["value"];
    if (!valueJson.is_number() || valueJson.is_boolean()) {
        error = "invalid value: value must be a numerical finite number";
        return false;
    }
    double value;
    try {
        value = valueJson.get<double>();
    } catch (const Json::exception&) {
        error = "invalid value: value must be a numerical finite number";
        return false;
    }
    if (!std::isfinite(value)) {
        error = "invalid value: value must be a finite number";
        return false;
    }

    record = aerowatch::TelemetryRecord(
        sensorId, timestamp, sensorType, value);
    return true;
}

} // namespace

namespace aerowatch {

JsonLinesReader::JsonLinesReader(std::istream& input, std::ostream& errors)
    : input_(input), errors_(errors) {}

bool JsonLinesReader::parseLine(const std::string& line,
                                TelemetryRecord& record,
                                std::string& error) {
    return ::parseRecord(line, record, error);
}

bool JsonLinesReader::read(TelemetryRecord& record) {
    std::string line;
    while (std::getline(input_, line)) {
        ++lineNumber_;
        if (line.empty()) {
            continue;
        }

        std::string error;
        if (parseLine(line, record, error)) {
            return true;
        }
        ++invalidRecordCount_;
        errors_ << "Line " << lineNumber_ << ": " << error << '\n';
    }
    return false;
}

std::vector<TelemetryRecord> JsonLinesReader::readAll() {
    std::vector<TelemetryRecord> records;
    readAll(records);
    return records;
}

std::size_t JsonLinesReader::readAll(
    std::vector<TelemetryRecord>& records) {
    TelemetryRecord record("", "", "", 0.0);
    std::size_t accepted = 0;
    while (read(record)) {
        records.push_back(std::move(record));
        ++accepted;
        record = TelemetryRecord("", "", "", 0.0);
    }
    errors_.flush();
    return accepted;
}

std::size_t JsonLinesReader::invalidRecordCount() const noexcept {
    return invalidRecordCount_;
}

bool parseTelemetryLine(const std::string& line,
                        TelemetryRecord& record,
                        std::string& error) {
    return JsonLinesReader::parseLine(line, record, error);
}

std::size_t readJsonLines(std::istream& input,
                          std::vector<TelemetryRecord>& records,
                          std::ostream& errors) {
    JsonLinesReader reader(input, errors);
    return reader.readAll(records);
}

} // namespace aerowatch
