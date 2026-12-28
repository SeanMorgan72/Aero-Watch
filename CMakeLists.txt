cmake_minimum_required(VERSION 3.16)

project(AeroWatch
    VERSION 0.1.0
    DESCRIPTION "Aerospace telemetry monitoring and fault-detection demonstrator"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(AeroWatchCore
    src/TelemetryRecord.cpp
    src/TelemetryRepository.cpp
    src/HistoricalRetrieval.cpp
    src/JsonLinesExporter.cpp
    src/JsonLinesReader.cpp
    src/SensorConfig.cpp
    src/AnomalyDetector.cpp
    src/Alert.cpp
    src/AlertManager.cpp
    src/DiagnosticSummary.cpp
)

target_include_directories(AeroWatchCore PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(MYSQLCLIENT QUIET mysqlclient)
endif()
if(MYSQLCLIENT_FOUND)
    target_include_directories(AeroWatchCore PRIVATE ${MYSQLCLIENT_INCLUDE_DIRS})
    target_link_libraries(AeroWatchCore PUBLIC ${MYSQLCLIENT_LINK_LIBRARIES})
else()
    find_library(MYSQLCLIENT_LIBRARY NAMES mysqlclient mariadb)
    find_path(MYSQLCLIENT_INCLUDE_DIR mysql/mysql.h)
    if(MYSQLCLIENT_LIBRARY AND MYSQLCLIENT_INCLUDE_DIR)
        target_include_directories(AeroWatchCore PRIVATE ${MYSQLCLIENT_INCLUDE_DIR})
        target_link_libraries(AeroWatchCore PUBLIC ${MYSQLCLIENT_LIBRARY})
    else()
        message(FATAL_ERROR "MySQL client development package is required")
    endif()
endif()

add_executable(AeroWatch src/main.cpp)
target_link_libraries(AeroWatch PRIVATE AeroWatchCore)

find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    enable_testing()
    add_test(
        NAME TelemetrySimulatorTests
        COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p "test_*.py"
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    )
endif()

find_package(GTest QUIET)
if(GTest_FOUND)
    enable_testing()
    add_executable(AeroWatchCppTests
        tests/JsonLinesReaderTests.cpp
        tests/SensorConfigTests.cpp
        tests/AnomalyDetectorTests.cpp
        tests/DiagnosticSummaryTests.cpp
        tests/TelemetryRepositoryTests.cpp
    )
    target_link_libraries(AeroWatchCppTests PRIVATE AeroWatchCore GTest::GTest GTest::Main)
    add_test(NAME AeroWatchCppTests COMMAND AeroWatchCppTests)
endif()

