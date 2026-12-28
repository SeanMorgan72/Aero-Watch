#include "HistoricalRetrieval.h"

#include <iomanip>
#include <sstream>

namespace aerowatch {
namespace {

std::string jsonEscape(const std::string& value) {
    std::ostringstream output;
    for (unsigned char character : value) {
        switch (character) {
        case '"': output << "\\\""; break;
        case '\\': output << "\\\\"; break;
        case '\b': output << "\\b"; break;
        case '\f': output << "\\f"; break;
        case '\n': output << "\\n"; break;
        case '\r': output << "\\r"; break;
        case '\t': output << "\\t"; break;
        default:
            if (character < 0x20) {
                output << "\\u"
                       << std::hex << std::setw(4)
                       << std::setfill('0')
                       << static_cast<unsigned int>(character)
                       << std::dec;
            } else {
                output << static_cast<char>(character);
            }
        }
    }
    return output.str();
}

std::string finiteNumber(double value) {
    std::ostringstream output;
    output << std::setprecision(17) << value;
    return output.str();
}

} // namespace

std::string telemetryRecordToJson(const TelemetryRecord& record) {
    std::ostringstream output;
    output << "{\"sensor_id\":\"" << jsonEscape(record.sensorId())
           << "\",\"timestamp\":\"" << jsonEscape(record.timestamp())
           << "\",\"sensor_type\":\"" << jsonEscape(record.sensorType())
           << "\",\"value\":" << finiteNumber(record.value()) << "}";
    return output.str();
}

std::string alertToJson(const Alert& alert) {
    std::ostringstream output;
    output << "{\"alert_id\":\"" << jsonEscape(alert.alertId())
           << "\",\"sensor_id\":\"" << jsonEscape(alert.sensorId())
           << "\",\"timestamp\":\"" << jsonEscape(alert.timestamp())
           << "\",\"sensor_type\":\"" << jsonEscape(alert.sensorType())
           << "\",\"recorded_value\":" << finiteNumber(alert.recordedValue())
           << ",\"minimum_threshold\":" << finiteNumber(alert.minimumThreshold())
           << ",\"maximum_threshold\":" << finiteNumber(alert.maximumThreshold())
           << ",\"severity\":\"" << jsonEscape(alert.severity())
           << "\",\"description\":\"" << jsonEscape(alert.description())
           << "\"}";
    return output.str();
}

std::string telemetryQueryResultToJson(
    const std::vector<TelemetryRecord>& records) {
    std::ostringstream output;
    output << "{\"ok\":true,\"count\":" << records.size() << ",\"data\":[";
    for (std::size_t index = 0; index < records.size(); ++index) {
        if (index != 0) output << ",";
        output << telemetryRecordToJson(records[index]);
    }
    output << "]}";
    return output.str();
}

std::string alertQueryResultToJson(const std::vector<Alert>& alerts) {
    std::ostringstream output;
    output << "{\"ok\":true,\"count\":" << alerts.size() << ",\"data\":[";
    for (std::size_t index = 0; index < alerts.size(); ++index) {
        if (index != 0) output << ",";
        output << alertToJson(alerts[index]);
    }
    output << "]}";
    return output.str();
}

std::string queryErrorToJson(const std::string& error) {
    std::ostringstream output;
    output << "{\"ok\":false,\"count\":0,\"data\":[],\"error\":\""
           << jsonEscape(error) << "\"}";
    return output.str();
}

} // namespace aerowatch
