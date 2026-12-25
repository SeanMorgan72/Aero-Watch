#include "JsonLinesReader.h"
#include "TelemetryRecord.h"

/**
 * @file JsonLinesReaderTests.cpp
 * @brief Tests JSON Lines parsing, validation, and resilient record ingestion.
 *
 * Verifies accepted records, malformed input handling, required fields, field
 * formats, numeric constraints, and continued processing after invalid lines.
 * Original author: Sean Morgan.
 */

#include <gtest/gtest.h>

#include <limits>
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

TEST(JsonLinesReaderTests, RejectsInvalidSensorIdTypeAndFormat) {
    for (const char* line : {
        "{\"sensor_id\":123,\"timestamp\":\"2026-12-23T12:00:00Z\",\"sensor_type\":\"TEMPERATURE\",\"value\":25}",
        "{\"sensor_id\":\"\",\"timestamp\":\"2026-12-23T12:00:00Z\",\"sensor_type\":\"TEMPERATURE\",\"value\":25}",
        "{\"sensor_id\":\"temp-000001\",\"timestamp\":\"2026-12-23T12:00:00Z\",\"sensor_type\":\"TEMPERATURE\",\"value\":25}",
    }) {
        std::string error;
        TelemetryRecord record("", "", "", 0.0);
        EXPECT_FALSE(JsonLinesReader::parseLine(line, record, error));
        EXPECT_NE(error.find("invalid sensor_id"), std::string::npos);
    }
}

TEST(JsonLinesReaderTests, RejectsInvalidTimestampTypeAndFormat) {
    for (const char* line : {
        "{\"sensor_id\":\"TEMP-000001\",\"timestamp\":123,\"sensor_type\":\"TEMPERATURE\",\"value\":25}",
        "{\"sensor_id\":\"TEMP-000001\",\"timestamp\":\"\",\"sensor_type\":\"TEMPERATURE\",\"value\":25}",
        "{\"sensor_id\":\"TEMP-000001\",\"timestamp\":\"2026-02-30T12:00:00Z\",\"sensor_type\":\"TEMPERATURE\",\"value\":25}",
        "{\"sensor_id\":\"TEMP-000001\",\"timestamp\":\"12/23/2026 12:00:00\",\"sensor_type\":\"TEMPERATURE\",\"value\":25}",
    }) {
        std::string error;
        TelemetryRecord record("", "", "", 0.0);
        EXPECT_FALSE(JsonLinesReader::parseLine(line, record, error));
        EXPECT_NE(error.find("invalid timestamp"), std::string::npos);
    }
}

TEST(JsonLinesReaderTests, RejectsInvalidSensorType) {
    for (const char* line : {
        "{\"sensor_id\":\"TEMP-000001\",\"timestamp\":\"2026-12-23T12:00:00Z\",\"sensor_type\":123,\"value\":25}",
        "{\"sensor_id\":\"TEMP-000001\",\"timestamp\":\"2026-12-23T12:00:00Z\",\"sensor_type\":\"\",\"value\":25}",
        "{\"sensor_id\":\"TEMP-000001\",\"timestamp\":\"2026-12-23T12:00:00Z\",\"sensor_type\":\"HUMIDITY\",\"value\":25}",
    }) {
        std::string error;
        TelemetryRecord record("", "", "", 0.0);
        EXPECT_FALSE(JsonLinesReader::parseLine(line, record, error));
        EXPECT_TRUE(error.find("sensor_type") != std::string::npos);
    }
}

TEST(JsonLinesReaderTests, RejectsInvalidValueTypesAndNonFiniteValues) {
    for (const char* line : {
        "{\"sensor_id\":\"TEMP-000001\",\"timestamp\":\"2026-12-23T12:00:00Z\",\"sensor_type\":\"TEMPERATURE\",\"value\":\"25\"}",
        "{\"sensor_id\":\"TEMP-000001\",\"timestamp\":\"2026-12-23T12:00:00Z\",\"sensor_type\":\"TEMPERATURE\",\"value\":true}",
        "{\"sensor_id\":\"TEMP-000001\",\"timestamp\":\"2026-12-23T12:00:00Z\",\"sensor_type\":\"TEMPERATURE\",\"value\":null}",
        "{\"sensor_id\":\"TEMP-000001\",\"timestamp\":\"2026-12-23T12:00:00Z\",\"sensor_type\":\"TEMPERATURE\",\"value\":1e400}",
    }) {
        std::string error;
        TelemetryRecord record("", "", "", 0.0);
        EXPECT_FALSE(JsonLinesReader::parseLine(line, record, error));
        EXPECT_TRUE(error.find("value") != std::string::npos);
    }
}

TEST(JsonLinesReaderTests, RejectsNonObjectAndMissingMultipleFields) {
    std::string error;
    TelemetryRecord record("", "", "", 0.0);

    EXPECT_FALSE(JsonLinesReader::parseLine("[]", record, error));
    EXPECT_EQ(error, "telemetry record must be a JSON object");

    EXPECT_FALSE(JsonLinesReader::parseLine(
        "{\"sensor_id\":\"TEMP-000001\"}", record, error));
    EXPECT_NE(error.find("missing required field(s): timestamp, sensor_type, value"),
              std::string::npos);
}

TEST(TelemetryRecordTests, RejectsDirectlyConstructedInvalidRecords) {
    EXPECT_FALSE(TelemetryRecord(" ", "", "", 0.0).isValid());
    EXPECT_FALSE(TelemetryRecord(
        "TEMP-000001", "2026-12-23", "TEMPERATURE", 25.0).isValid());
    EXPECT_FALSE(TelemetryRecord(
        "TEMP-000001", "2026-12-23T12:00:00Z", "HUMIDITY", 25.0).isValid());
    EXPECT_FALSE(TelemetryRecord(
        "TEMP-000001", "2026-12-23T12:00:00Z", "TEMPERATURE",
        std::numeric_limits<double>::quiet_NaN()).isValid());
    EXPECT_FALSE(TelemetryRecord(
        "TEMP-000001", "2026-12-23T12:00:00Z", "TEMPERATURE",
        std::numeric_limits<double>::infinity()).isValid());
    EXPECT_FALSE(TelemetryRecord(
        "TEMP-000001", "2026-12-23T12:00:00Z", "TEMPERATURE",
        -std::numeric_limits<double>::infinity()).isValid());
}
