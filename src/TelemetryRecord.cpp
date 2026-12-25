#include "TelemetryRecord.h"

/**
 * @file TelemetryRecord.cpp
 * @brief Implements the telemetry record model and its validation rules.
 *
 * Owns telemetry fields and verifies sensor IDs, supported sensor types, ISO
 * 8601 timestamps, and finite numeric readings for use across the C++ core.
 * Original author: Sean Morgan.
 */

#include <cmath>
#include <regex>
#include <utility>

namespace aerowatch {
namespace {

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
    if (month == 2 && isLeapYear(std::stoi(match[1].str()))) {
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
            if (offset.size() != 5) {
                return false;
            }
            const int offsetHour = std::stoi(offset.substr(0, 2));
            const int offsetMinute = std::stoi(offset.substr(3, 2));
            if (offsetHour > 14 || offsetMinute > 59
                || (offsetHour == 14 && offsetMinute != 0)) {
                return false;
            }
        }
    }
    return true;
}

} // namespace

TelemetryRecord::TelemetryRecord(std::string sensorId,
                                 std::string timestamp,
                                 std::string sensorType,
                                 double value)
    : sensorId_(std::move(sensorId)),
      timestamp_(std::move(timestamp)),
      sensorType_(std::move(sensorType)),
      value_(value) {}

const std::string& TelemetryRecord::sensorId() const noexcept {
    return sensorId_;
}

const std::string& TelemetryRecord::timestamp() const noexcept {
    return timestamp_;
}

const std::string& TelemetryRecord::sensorType() const noexcept {
    return sensorType_;
}

double TelemetryRecord::value() const noexcept {
    return value_;
}

bool TelemetryRecord::isValid() const noexcept {
    return std::regex_match(sensorId_, sensorIdPattern)
        && validTimestamp(timestamp_)
        && (sensorType_ == "TEMPERATURE"
            || sensorType_ == "PRESSURE"
            || sensorType_ == "VIBRATION"
            || sensorType_ == "VOLTAGE")
        && std::isfinite(value_);
}

} // namespace aerowatch
