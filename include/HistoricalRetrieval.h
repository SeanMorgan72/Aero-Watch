#pragma once

#include "Alert.h"
#include "TelemetryRecord.h"

#include <string>
#include <vector>

namespace aerowatch {

std::string telemetryRecordToJson(const TelemetryRecord& record);
std::string alertToJson(const Alert& alert);
std::string telemetryQueryResultToJson(
    const std::vector<TelemetryRecord>& records);
std::string alertQueryResultToJson(const std::vector<Alert>& alerts);
std::string queryErrorToJson(const std::string& error);

} // namespace aerowatch
