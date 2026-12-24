#pragma once

#include "TelemetryRecord.h"

#include <cstddef>
#include <iosfwd>
#include <iostream>
#include <string>
#include <vector>

namespace aerowatch {

class JsonLinesReader {
public:
    explicit JsonLinesReader(std::istream& input,
                             std::ostream& errors = std::cerr);

    std::vector<TelemetryRecord> readAll();
    std::size_t readAll(std::vector<TelemetryRecord>& records);
    bool read(TelemetryRecord& record);

    static bool parseLine(const std::string& line,
                          TelemetryRecord& record,
                          std::string& error);

    std::size_t invalidRecordCount() const noexcept;

private:
    std::istream& input_;
    std::ostream& errors_;
    std::size_t lineNumber_ = 0;
    std::size_t invalidRecordCount_ = 0;
};

// Convenience functions for callers that do not need reader state.
bool parseTelemetryLine(const std::string& line,
                        TelemetryRecord& record,
                        std::string& error);
std::size_t readJsonLines(std::istream& input,
                          std::vector<TelemetryRecord>& records,
                          std::ostream& errors = std::cerr);

} // namespace aerowatch
