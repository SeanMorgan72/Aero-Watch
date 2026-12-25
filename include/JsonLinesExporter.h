#pragma once

/**
 * @file JsonLinesExporter.h
 * @brief Declares JSON Lines serialization for telemetry records.
 *
 * Defines the exporter interface used to validate and write one or more
 * TelemetryRecord values to output streams. It serves the C++ application's
 * generation and ingest workflows and is implemented by JsonLinesExporter.cpp.
 * Original author: Sean Morgan.
 */

#include "TelemetryRecord.h"

#include <ostream>
#include <cstddef>
#include <string>
#include <vector>

namespace aerowatch {

class JsonLinesExporter {
public:
    explicit JsonLinesExporter(std::ostream& output);

    bool write(const TelemetryRecord& record);
    bool exportRecord(const TelemetryRecord& record);
    std::size_t writeAll(const std::vector<TelemetryRecord>& records);
    std::size_t exportRecords(const std::vector<TelemetryRecord>& records);

private:
    std::ostream& output_;
};

bool exportJsonLine(std::ostream& output, const TelemetryRecord& record);
bool exportJsonLines(std::ostream& output,
                     const std::vector<TelemetryRecord>& records);

} // namespace aerowatch
