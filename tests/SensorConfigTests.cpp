#include "SensorConfig.h"

/**
 * @file SensorConfigTests.cpp
 * @brief Tests sensor configuration loading and validation behavior.
 *
 * Covers supported JSON structures, threshold aliases, duplicate IDs, malformed
 * JSON, missing fields, invalid values, and unavailable configuration files.
 * Original author: Sean Morgan.
 */

#include <gtest/gtest.h>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

std::filesystem::path writeConfig(const std::string& contents) {
    const std::filesystem::path path =
        std::filesystem::temp_directory_path()
        / ("aerowatch-config-" + std::to_string(
            std::hash<std::string>{}(contents)) + ".json");
    std::ofstream output(path, std::ios::trunc);
    output << contents;
    return path;
}

} // namespace

TEST(SensorConfigTests, LoadsValidConfigurationFromSensorsObject) {
    const std::filesystem::path path = writeConfig(
        "{\"sensors\":["
        "{\"sensor_id\":\"TEMP-000001\",\"sensor_type\":\"TEMPERATURE\","
        "\"min_threshold\":20.0,\"max_threshold\":30.0},"
        "{\"sensor_id\":\"PRESS-000002\",\"sensor_type\":\"PRESSURE\","
        "\"minimumThreshold\":980.0,\"maximumThreshold\":1020.0,"
        "\"enabled\":false}"
        "]}");

    aerowatch::ConfigurationManager manager =
        aerowatch::ConfigurationManager::loadFile(path.string());
    ASSERT_EQ(manager.size(), 2u);
    EXPECT_EQ(manager.find("TEMP-000001")->minimumThreshold(), 20.0);
    EXPECT_EQ(manager.find("TEMP-000001")->maximumThreshold(), 30.0);
    EXPECT_EQ(manager.find("PRESS-000002")->minimum(), 980.0);
    EXPECT_EQ(manager.find("PRESS-000002")->maximum(), 1020.0);
    EXPECT_FALSE(manager.find("PRESS-000002")->enabled());
    EXPECT_TRUE(manager.find("UNKNOWN-000999") == nullptr);

    std::filesystem::remove(path);
}

TEST(SensorConfigTests, LoadsCustomSeverityRules) {
    std::istringstream input(
        "{\"sensors\":[{"
        "\"sensor_id\":\"TEMP-000001\","
        "\"sensor_type\":\"TEMPERATURE\","
        "\"min_threshold\":20.0,\"max_threshold\":30.0,"
        "\"severity_rules\":{\"info_maximum\":0.02,"
        "\"low_maximum\":0.08,\"medium_maximum\":0.20,"
        "\"high_maximum\":0.40}"
        "}]}");

    aerowatch::ConfigurationManager manager =
        aerowatch::ConfigurationManager::load(input, "severity-test.json");
    const aerowatch::SensorConfig* config =
        manager.find("TEMP-000001");
    ASSERT_NE(config, nullptr);
    EXPECT_DOUBLE_EQ(config->severityRules().infoMaximum, 0.02);
    EXPECT_DOUBLE_EQ(config->severityRules().lowMaximum, 0.08);
    EXPECT_DOUBLE_EQ(config->severityRules().mediumMaximum, 0.20);
    EXPECT_DOUBLE_EQ(config->severityRules().highMaximum, 0.40);
}

TEST(SensorConfigTests, RejectsInvalidSeverityRuleOrdering) {
    std::istringstream input(
        "{\"sensors\":[{"
        "\"sensor_id\":\"TEMP-000001\","
        "\"sensor_type\":\"TEMPERATURE\","
        "\"min_threshold\":20.0,\"max_threshold\":30.0,"
        "\"severity_rules\":{\"info_maximum\":0.20,"
        "\"low_maximum\":0.10,\"medium_maximum\":0.30,"
        "\"high_maximum\":0.40}"
        "}]}");

    EXPECT_THROW(
        aerowatch::ConfigurationManager::load(input, "severity-test.json"),
        std::invalid_argument);
}

TEST(SensorConfigTests, LoadsValidTopLevelArray) {
    const std::filesystem::path path = writeConfig(
        "[{\"sensor_id\":\"VIBR-000003\",\"sensor_type\":\"VIBRATION\","
        "\"minimum\":0.2,\"maximum\":4.0}]");

    const auto configurations =
        aerowatch::loadSensorConfigurations(path.string());
    ASSERT_EQ(configurations.size(), 1u);
    EXPECT_TRUE(configurations[0].isValid());
    EXPECT_EQ(configurations[0].sensorId(), "VIBR-000003");

    std::filesystem::remove(path);
}

TEST(SensorConfigTests, RejectsDuplicateSensorIdentifiers) {
    const std::filesystem::path path = writeConfig(
        "{\"sensors\":["
        "{\"sensor_id\":\"TEMP-000001\",\"sensor_type\":\"TEMPERATURE\","
        "\"min_threshold\":20,\"max_threshold\":30},"
        "{\"sensor_id\":\"TEMP-000001\",\"sensor_type\":\"TEMPERATURE\","
        "\"min_threshold\":21,\"max_threshold\":31}"
        "]}");

    try {
        aerowatch::ConfigurationManager::loadFile(path.string());
        FAIL() << "Expected duplicate sensor identifier to throw";
    } catch (const std::invalid_argument& error) {
        const std::string message = error.what();
        EXPECT_NE(message.find("duplicate sensor identifier"),
                  std::string::npos);
        EXPECT_NE(message.find("TEMP-000001"), std::string::npos);
        EXPECT_NE(message.find("sensor_id"), std::string::npos);
    }

    std::filesystem::remove(path);
}

TEST(SensorConfigTests, RejectsMinimumAboveMaximum) {
    const std::filesystem::path path = writeConfig(
        "{\"sensors\":["
        "{\"sensor_id\":\"VOLT-000004\",\"sensor_type\":\"VOLTAGE\","
        "\"min_threshold\":14.2,\"max_threshold\":11.8}"
        "]}");

    try {
        aerowatch::ConfigurationManager::loadFile(path.string());
        FAIL() << "Expected invalid thresholds to throw";
    } catch (const std::invalid_argument& error) {
        const std::string message = error.what();
        EXPECT_NE(message.find("minimum threshold 14.2"),
                  std::string::npos);
        EXPECT_NE(message.find("exceeds maximum threshold 11.8"),
                  std::string::npos);
        EXPECT_NE(message.find("VOLT-000004"), std::string::npos);
    }

    std::filesystem::remove(path);
}

TEST(SensorConfigTests, RejectsMalformedJsonWithActionableError) {
    const std::filesystem::path path = writeConfig("{bad json");
    try {
        aerowatch::ConfigurationManager::loadFile(path.string());
        FAIL() << "Expected malformed JSON to throw";
    } catch (const std::invalid_argument& error) {
        const std::string message = error.what();
        EXPECT_NE(message.find("malformed sensor configuration JSON"),
                  std::string::npos);
        EXPECT_NE(message.find(path.string()), std::string::npos);
    }
    std::filesystem::remove(path);
}

TEST(SensorConfigTests, ReportsMissingRequiredFields) {
    std::istringstream input(
        "{\"sensors\":[{\"sensor_id\":\"TEMP-000001\"}]}");
    try {
        aerowatch::ConfigurationManager::load(input, "test-input.json");
        FAIL() << "Expected missing fields to throw";
    } catch (const std::invalid_argument& error) {
        const std::string message = error.what();
        EXPECT_NE(message.find("missing required field(s):"), std::string::npos);
        EXPECT_NE(message.find("sensor_type"), std::string::npos);
        EXPECT_NE(message.find("min_threshold"), std::string::npos);
        EXPECT_NE(message.find("max_threshold"), std::string::npos);
    }
}

TEST(SensorConfigTests, RejectsInvalidSensorFieldsAndNumbers) {
    const char* invalidConfigs[] = {
        "{\"sensors\":[{\"sensor_id\":\"temp-000001\",\"sensor_type\":\"TEMPERATURE\",\"min_threshold\":20,\"max_threshold\":30}]}",
        "{\"sensors\":[{\"sensor_id\":\"TEMP-000001\",\"sensor_type\":\"HUMIDITY\",\"min_threshold\":20,\"max_threshold\":30}]}",
        "{\"sensors\":[{\"sensor_id\":\"TEMP-000001\",\"sensor_type\":\"TEMPERATURE\",\"min_threshold\":\"20\",\"max_threshold\":30}]}",
        "{\"sensors\":[{\"sensor_id\":\"TEMP-000001\",\"sensor_type\":\"TEMPERATURE\",\"min_threshold\":20,\"max_threshold\":null}]}"
    };
    for (const char* contents : invalidConfigs) {
        std::istringstream input(contents);
        EXPECT_THROW(
            aerowatch::ConfigurationManager::load(input, "test-input.json"),
            std::invalid_argument);
    }
}

TEST(SensorConfigTests, ReportsMissingConfigurationFile) {
    const std::string path =
        (std::filesystem::temp_directory_path()
         / "aerowatch-config-does-not-exist.json").string();
    std::filesystem::remove(path);
    try {
        aerowatch::ConfigurationManager::loadFile(path);
        FAIL() << "Expected missing file to throw";
    } catch (const std::runtime_error& error) {
        EXPECT_NE(std::string(error.what()).find("unable to open"),
                  std::string::npos);
        EXPECT_NE(std::string(error.what()).find(path),
                  std::string::npos);
    }
}
