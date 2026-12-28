# AeroWatch

**Aerospace telemetry monitoring and fault-detection demonstrator**

AeroWatch is a public, unclassified software engineering demonstration for ingesting simulated aerospace sensor telemetry, validating readings, detecting threshold violations, generating diagnostic alerts, and retaining historical results.

> **Current project status:** the repository includes the C++17 CMake application skeleton plus a dependency-free Python telemetry simulator for JSON Lines testing.

## Project Objectives

- Demonstrate modular C++17 software engineering for telemetry processing.
- Provide a Python 3 telemetry generator with normal and abnormal scenarios.
- Apply configurable threshold-based anomaly detection.
- Reject malformed telemetry while continuing to process valid records.
- Create timestamped, severity-based diagnostic alerts.
- Persist telemetry and alerts for historical retrieval.
- Establish unit, integration, system, regression, and performance testing.
- Produce traceable engineering documentation and automated build/test workflows.

## Key Features

| Feature | Intended behavior | Status |
|---|---|---|
| Telemetry simulation | Generate timestamped JSON readings for temperature, pressure, vibration, and voltage sensors | Implemented |
| Telemetry validation | Reject missing fields, malformed timestamps, unknown sensors, and invalid numeric values | Implemented |
| Threshold monitoring | Compare readings with configurable minimum and maximum sensor limits | Implemented |
| Anomaly detection | Classify readings as `NORMAL` or `ANOMALOUS` using deterministic rules | Implemented |
| Alert management | Produce alerts with ID, sensor, timestamp, severity, value, range, and diagnostic description | Implemented |
| Event logging | Record invalid input, anomaly detection, configuration problems, and processing errors | Planned |
| Historical retrieval | Retrieve stored telemetry and alerts | Implemented |
| Data persistence | Store sensors, telemetry, and alerts | Implemented |
| Command-line interface | Display status, results, alerts, and historical records | Planned |
| Automated verification | Run C++ unit and integration tests and CI builds | Planned |

Machine learning is explicitly excluded from the initial release; the first implementation is intended to remain deterministic and explainable.

## System Architecture

AeroWatch uses a modular, layered design with simulation, application, data, and reporting responsibilities.

```mermaid
flowchart TB
    subgraph Simulation["Simulation Layer"]
        PY["Python Telemetry Simulator"]
        JSON["Timestamped JSON telemetry"]
        PY --> JSON
    end

    subgraph Application["C++ Application"]
        IN["Telemetry Input"]
        VAL["Telemetry Validation"]
        PROC["Telemetry Processing"]
        DET["Anomaly Detection"]
        ALERT["Alert Management"]
        CFG["Configuration Management"]
        IN --> VAL
        VAL -->|Valid| PROC
        VAL -->|Invalid| LOG["Diagnostic Log"]
        PROC --> DET
        DET --> ALERT
        CFG --> DET
    end

    subgraph Data["Data Layer"]
        REPO["Telemetry Repository"]
        DB[("Persistent database")]
        REPO --> DB
    end

    subgraph Reporting["Reporting Layer"]
        CLI["Command-Line Interface"]
    end

    JSON --> IN
    PROC --> REPO
    ALERT --> REPO
    ALERT --> CLI
    LOG --> CLI
```

The processing flow is:

1. Load and validate sensor configuration.
2. Generate or receive a telemetry record.
3. Validate the record structure, timestamp, sensor identity, and numeric value.
4. Reject invalid records while allowing later valid records to continue.
5. Evaluate valid readings against configured thresholds.
6. Persist normal and anomalous telemetry.
7. Generate and display alerts for anomalous readings.
8. Retrieve historical telemetry and alerts when requested.

## Technology Stack

| Area | Documented technology |
|---|---|
| Primary application | C++17 |
| Telemetry simulator | Python 3 |
| Build system | CMake |
| Testing | GoogleTest |
| Persistence | MySQL |
| Telemetry format | JSON |
| CI/CD | GitHub Actions |
| Development target | Ubuntu Linux with GCC |
| Database access | Parameterized queries |

The database technology should be considered a documented design conflict: the requirements, database design, and release plan specify MySQL, but one component-diagram label says SQLite. The documentation is therefore consistent in selecting MySQL for implementation, with SQLite appearing only as a conflicting diagram label.

## Project Directory Structure

```text
Aero-Watch/
├── config/                    # Intended sensor/application configuration
├── data/                      # Demonstration or local data
├── docs/                      # Engineering documentation
│   └── diagrams/              # Mermaid architecture and behavior diagrams
├── include/                   # Intended public C++ headers
├── scripts/                   # Intended build, setup, or utility scripts
├── simulator/                 # Intended Python telemetry simulator
├── src/                       # Intended C++ implementation
├── tests/                     # Intended unit and integration tests
├── LICENSE                    # MIT License
└── README.md
```

The `src/` directory contains the initial C++ application entry point. The remaining component directories represent planned implementations and will be populated as development proceeds.

## Installation and Setup

The documented prerequisite environment is:

- Ubuntu Linux
- A C++ compiler with C++17 support (GCC or Clang)
- CMake 3.16 or newer

### Configure and build with CMake

From the project root, create a clean out-of-source build directory and configure the project:

```bash
cmake -S . -B build
```

Compile the application:

```bash
cmake --build build
```

For a clean rebuild, remove the build directory before configuring:

```bash
rm -rf build
cmake -S . -B build
cmake --build build
```

Optionally select a specific build type:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Usage Instructions

After a successful build, run the executable from the project root:

```bash
./build/AeroWatch
```

The current executable confirms that the C++17 application is built and ready for telemetry functionality.

The C++ application exports generated telemetry as JSON Lines. It writes to
standard output by default:

```bash
./build/AeroWatch --count 25
```

## MySQL Persistence

MySQL persistence is opt-in for both generated and ingested telemetry. Install
the MySQL/MariaDB client development package, start MySQL, create a database
user, and export the following environment variables:

```bash
sudo apt-get install mysql-client libmysqlclient-dev
export AEROWATCH_MYSQL_HOST=127.0.0.1
export AEROWATCH_MYSQL_PORT=3306
export AEROWATCH_MYSQL_DATABASE=aerowatch
export AEROWATCH_MYSQL_USER=aerowatch
export AEROWATCH_MYSQL_PASSWORD='change-me'
```

The database user needs `CREATE`, `ALTER`, and `INSERT` privileges for the
configured database. AeroWatch creates the database if permitted and creates
the `telemetry` table automatically.

Persist generated telemetry:

```bash
./build/AeroWatch --count 25 --persist
```

Persist valid records from JSON Lines:

```bash
./build/AeroWatch ingest --input telemetry.jsonl --persist
```

Retrieve historical records as JSON:

```bash
./build/AeroWatch query --telemetry-sensor TEMP-000001
./build/AeroWatch query --alerts
```

Query results use a consistent JSON envelope with `ok`, `count`, `data`, and
`error` fields. Telemetry entries include `sensor_id`, `timestamp`,
`sensor_type`, and `value`. Alert entries include `alert_id`, `sensor_id`,
`timestamp`, `sensor_type`, reading and threshold values, `severity`, and
`description`.

Invalid JSON Lines remain rejected by the reader and database insertion only
uses prepared statements. Database failures are reported on standard error and
cause the command to exit with status 2.

Write the same JSON Lines records to a file with `--output`, `--file`, or `-o`:

```bash
./build/AeroWatch --count 25 --output telemetry.jsonl
```

It also ingests JSON Lines from standard input or a file. Invalid records are
reported with their line number and valid records continue to be processed:

```bash
cat telemetry.jsonl | ./build/AeroWatch ingest
./build/AeroWatch ingest --input telemetry.jsonl --output accepted.jsonl
```

Each line is a complete JSON object containing `sensor_id`, `timestamp`,
`sensor_type`, and finite numeric `value` fields. Use `-n` or `--count` to
control the number of generated records.

### Sensor telemetry simulator

Generate 25 mixed-scenario JSON Lines records:

```bash
python3 simulator_cli.py generate --count 25 --interval 0.1 --seed 42
```

Pipe telemetry to the receiving interface:

```bash
python3 simulator_cli.py generate --count 25 --scenario normal |
  python3 simulator_cli.py receive
```

Use TCP transmission for AeroWatch integration testing:

```bash
# Terminal 1
python3 simulator_cli.py receive --input tcp --port 5055

# Terminal 2
python3 simulator_cli.py generate --count 10 --host 127.0.0.1 --port 5055
```

Supported CLI sensor types are `TEMPERATURE`, `PRESSURE`, `VIBRATION`, and `VOLTAGE`.
Use `--types TEMPERATURE,VOLTAGE`, `--scenario abnormal`, or `--scenario normal`
to control the generated data. Each record contains `sensor_id`, `timestamp`,
`sensor_type`, and a finite numerical `value`.
Use `--anomaly-rate 0.25` to set anomalous probability in mixed mode and
`--seed 42` for repeatable demonstrations. Custom thresholds can be supplied
with repeated `--threshold TYPE=LOW,HIGH` options, for example:
`--threshold TEMPERATURE=21,29 --threshold VIBRATION=0.5,3.5`.

The intended telemetry input format is JSON:

```json
{
  "sensor_id": "TEMP-001",
  "timestamp": "2026-12-18T12:00:00Z",
  "sensor_type": "TEMPERATURE",
  "value": 74.5
}
```

Supported sensor categories are temperature, pressure, vibration, and voltage.

### Alert severity

Anomalous readings are assigned `INFO`, `LOW`, `MEDIUM`, `HIGH`, or `CRITICAL`.
Severity is based on the percentage deviation outside the configured sensor range:

| Severity | Deviation from the nearest threshold |
|---|---|
| `INFO` | 0% through 5% of the threshold span |
| `LOW` | greater than 5% through 10% |
| `MEDIUM` | greater than 10% through 25% |
| `HIGH` | greater than 25% through 50% |
| `CRITICAL` | greater than 50% |

The default thresholds can be overridden per sensor with `severity_rules` in
sensor JSON. Values are ratios of the threshold span:

```json
{
  "sensor_id": "TEMP-000001",
  "sensor_type": "TEMPERATURE",
  "min_threshold": 20.0,
  "max_threshold": 30.0,
  "severity_rules": {
    "info_maximum": 0.05,
    "low_maximum": 0.10,
    "medium_maximum": 0.25,
    "high_maximum": 0.50
  }
}
```

The CLI prints a bracketed severity label before each alert, for example
`[CRITICAL] Alert ALERT-1: ...`.

Ingested telemetry is evaluated as each JSON Lines record arrives. Live alerts
are written to standard error and include the sensor identifier, recorded
value, detection status, severity, and alert identifier. After each alert, the
CLI refreshes a summary with the total alert count, below/above-threshold
detection counts, and per-sensor reading and alert statistics. A final summary
is printed when ingestion or generation completes.

## Testing Strategy

The planned verification approach is:

- **Unit testing:** independently test validation, anomaly detection, configuration, alert management, and related classes.
- **Integration testing:** verify telemetry input, processing, anomaly detection, alert persistence, and repository communication.
- **System testing:** process simulated normal and abnormal telemetry through the complete application.
- **Regression testing:** rerun previously passing tests after changes.
- **Performance testing:** process at least 100,000 records and measure the target of 1,000 records per second.
- **Acceptance verification:** confirm mandatory functional requirements pass and no unresolved critical defects remain.

GoogleTest is the designated test framework. GitHub Actions is intended to compile the project and execute automated tests. The initial requirements traceability matrix marks requirements as not verified, and no test results or benchmark evidence are currently documented in the repository.

## Development Methodology

The project uses an iterative, Agile-inspired workflow. Each feature phase is intended to produce working software and verification evidence before completion.

Planned practices include:

- Main branch for stable releases.
- Feature branches for development.
- Pull requests for review and integration.
- Descriptive commit messages.
- Version tags for releases.
- Test-first or test-supported implementation for requirements.
- Traceability between requirements, components, and test cases.
- A release gated on mandatory implementation, passing tests, successful builds, complete documentation, and recorded known defects.

## Project Documentation

| Document | Purpose |
|---|---|
| [Project Charter](docs/project-charter.md) | Purpose, scope, objectives, stakeholders, and success criteria |
| [Software Requirements Specification](docs/software-requirements-specification.md) | Functional, nonfunctional, interface, and acceptance requirements |
| [System Architecture Design](docs/system-architecture-design.md) | Layered architecture, components, data flow, and failure handling |
| [Software Design Description](docs/software-design-description.md) | Proposed classes, processing logic, coding, and memory-management rules |
| [Database Design Document](docs/database-design-document.md) | Intended MySQL tables, relationships, integrity, and retention |
| [Interface Control Document](docs/interface-control-document.md) | Telemetry JSON interface |
| [Software Test Plan](docs/software-test-plan.md) | Test levels, environment, cases, reporting, and acceptance criteria |
| [Requirements Traceability Matrix](docs/requirements-traceability-matrix.md) | Requirement-to-component-to-test mapping |
| [Development and Release Plan](docs/development-release-plan.md) | Incremental phases and release criteria |
| [Cybersecurity Plan](docs/cybersecurity-plan.md) | Validation, memory safety, database, logging, CI, and threat controls |
| [Risk Management Plan](docs/risk-management-plan.md) | Project risks and mitigation strategies |

### Design Diagrams

- [Component Diagram](docs/diagrams/component-diagram.md)
- [Class Diagram](docs/diagrams/class-diagram.md)
- [Sequence Diagram](docs/diagrams/sequence-diagram.md)
- [Activity Diagram](docs/diagrams/activity-diagram.md)

## Development Roadmap

| Phase | Planned deliverable | Status |
|---|---|---|
| 1. Project foundation | Repository structure, CMake, C++ skeleton, Linux setup | Planned |
| 2. Telemetry generation | Python simulator and JSON scenarios | Planned |
| 3. Core processing | Telemetry structures, input, validation, configuration, processor | Planned |
| 4. Anomaly detection | Threshold logic, severity, alerts, diagnostic logging | Planned |
| 5. Persistence | MySQL repository, telemetry/alert storage, retrieval | Planned |
| 6. Verification | Unit/integration/system tests, benchmark, traceability | Planned |
| 7. Automation and release | GitHub Actions, Docker support, final docs, demonstration, v1.0 | Planned |

Potential future enhancements include a graphical dashboard, additional anomaly algorithms, historical trend analysis, richer simulation scenarios, message queues, and expanded performance testing. These are not committed scope for the initial release.

## Contributing

Contributions should preserve the project's documented scope and software engineering practices:

- Keep the implementation modular and traceable to the requirements.
- Add or update tests for behavior changes.
- Do not introduce machine-learning dependencies in the initial deterministic implementation.
- Use C++17, CMake, Python 3, and documented interfaces consistently.
- Validate external input defensively.
- Use parameterized database queries.
- Avoid committing credentials or database artifacts.
- Update relevant documentation and the requirements traceability matrix.
- Document known defects and benchmark evidence for release work.

Repository-specific issue and pull-request templates are not currently present.

## License and Author

AeroWatch is licensed under the [MIT License](LICENSE).

Copyright (c) 2026 Sean Morgan.
