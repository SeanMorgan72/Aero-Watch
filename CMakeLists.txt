cmake_minimum_required(VERSION 3.16)

project(AeroWatch
    VERSION 0.1.0
    DESCRIPTION "Aerospace telemetry monitoring and fault-detection demonstrator"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(AeroWatch
    src/main.cpp
    src/TelemetryRecord.cpp
    src/JsonLinesExporter.cpp
)

target_include_directories(AeroWatch PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    enable_testing()
    add_test(
        NAME TelemetrySimulatorTests
        COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p "test_*.py"
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    )
endif()

