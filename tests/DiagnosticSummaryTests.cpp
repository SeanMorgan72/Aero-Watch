#include "DiagnosticSummary.h"

#include <gtest/gtest.h>

#include <sstream>
#include <string>

TEST(DiagnosticSummaryTests, TracksDetectionCountsAndSensorRanges) {
    aerowatch::DiagnosticSummary summary;

    summary.record("TEMP-000001", 25.0,
                   aerowatch::DetectionStatus::NORMAL);
    summary.record("TEMP-000001", 19.0,
                   aerowatch::DetectionStatus::BELOW_MINIMUM);
    summary.record("TEMP-000001", 31.0,
                   aerowatch::DetectionStatus::ABOVE_MAXIMUM);
    summary.record("PRESS-000002", 979.0,
                   aerowatch::DetectionStatus::BELOW_MINIMUM);

    EXPECT_EQ(summary.totalAlerts(), 3u);
    EXPECT_EQ(summary.belowMinimumCount(), 2u);
    EXPECT_EQ(summary.aboveMaximumCount(), 1u);

    const auto& sensors = summary.sensors();
    ASSERT_EQ(sensors.size(), 2u);
    EXPECT_EQ(sensors.at("TEMP-000001").readings, 3u);
    EXPECT_EQ(sensors.at("TEMP-000001").alerts, 2u);
    EXPECT_DOUBLE_EQ(
        sensors.at("TEMP-000001").minimumAlertValue, 19.0);
    EXPECT_DOUBLE_EQ(
        sensors.at("TEMP-000001").maximumAlertValue, 31.0);
}

TEST(DiagnosticSummaryTests, PrintsStructuredLiveAndFinalSummary) {
    aerowatch::DiagnosticSummary summary;
    summary.record("VOLT-000004", 14.5,
                   aerowatch::DetectionStatus::ABOVE_MAXIMUM);

    std::ostringstream output;
    summary.print(output, false);
    const std::string live = output.str();
    EXPECT_NE(live.find("AeroWatch Diagnostic Summary (Updated)"),
              std::string::npos);
    EXPECT_NE(live.find("Total alerts: 1"), std::string::npos);
    EXPECT_NE(live.find("ABOVE_MAXIMUM: 1"), std::string::npos);
    EXPECT_NE(live.find("VOLT-000004"), std::string::npos);

    output.str("");
    output.clear();
    summary.print(output, true);
    EXPECT_NE(output.str().find("AeroWatch Diagnostic Summary (Final)"),
              std::string::npos);
}
