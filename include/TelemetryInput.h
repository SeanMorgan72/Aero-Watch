#pragma once

/**
 * @file TelemetryInput.h
 * @brief Compatibility alias for the telemetry JSON Lines input interface.
 *
 * Exposes JsonLinesReader as TelemetryInput so callers can use the project-level
 * input abstraction while retaining the concrete reader implementation.
 * Original author: Sean Morgan.
 */

#include "JsonLinesReader.h"

namespace aerowatch {

using TelemetryInput = JsonLinesReader;

} // namespace aerowatch
