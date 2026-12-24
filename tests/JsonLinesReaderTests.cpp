#include "JsonLinesReader.h"
#include "TelemetryRecord.h"

#include <gtest/gtest.h>

#include <sstream>
#include <string>

using aerowatch::JsonLinesReader;
using aerowatch::TelemetryRecord;

TEST(JsonLinesReaderTests, ParsesValidRecord) {
    std::istringstream input(
        "{\"sensor_id\":\"TEMP-000001\",\"timestamp\":\"2026-12-23T12:00:00Z\","
        "\"sensor_type\":\"TEMPERATURE\",\"value\":25.5}\n");
    std::ostringstream errors;
    JsonLinesReader reader(input, errors);

    TelemetryRecord record("", "", "", 0.0);
    ASSERT_TRUE(reader.read(record));
    EXPECT_EQ(record.sensorId(), "TEMP-000001");
    EXPECT_EQ(record.timestamp(), "2026-12-23T12:00:00Z");
    EXPECT_EQ(record.sensorType(), "TEMPERATURE");
    EXPECT_DOUBLE_EQ(record.value(), 25.5);
    EXPECT_TRUE(errors.str().empty());
}

TEST(JsonLinesReaderTests, RejectsMissingRequiredField) {
    std::string error;
    TelemetryRecord record("", "", "", 0.0);
    const bool parsed = JsonLinesReader::parseLine(
        "{\"sensor_id\":\"TEMP-000001\",\"timestamp\":\"2026-12-23T12:00:00Z\","
        "\"sensor_type\":\"TEMPERATURE\"}",
        record,
        error);

    EXPECT_FALSE(parsed);
    EXPECT_NE(error.find("missing required field(s): value"), std::string::npos);
}

TEST(JsonLinesReaderTests, RejectsMalformedJson) {
    std::string error;
    TelemetryRecord record("", "", "", 0.0);
    const bool parsed = JsonLinesReader::parseLine("{bad json", record, error);

    EXPECT_FALSE(parsed);
    EXPECT_EQ(error, "invalid JSON");
}

TEST(JsonLinesReaderTests, ContinuesAfterInvalidRecord) {
    std::istringstream input(
        "{bad json\n"
        "{\"sensor_id\":\"TEMP-000001\",\"timestamp\":\"2026-12-23T12:00:00Z\","
        "\"sensor_type\":\"TEMPERATURE\",\"value\":25.0}\n"
        "{\"sensor_id\":\"PRESS-000002\",\"timestamp\":\"2026-12-23T12:00:01Z\","
        "\"sensor_type\":\"PRESSURE\",\"value\":1001.5}\n");
    std::ostringstream errors;
    JsonLinesReader reader(input, errors);

    std::vector<TelemetryRecord> records;
    EXPECT_EQ(reader.readAll(records), 2u);
    EXPECT_EQ(records.size(), 2u);
    EXPECT_EQ(reader.invalidRecordCount(), 1u);
    EXPECT_NE(errors.str().find("Line 1: invalid JSON"), std::string::npos);
}
