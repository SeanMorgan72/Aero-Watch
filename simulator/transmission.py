"""Transmit and receive AeroWatch telemetry records.

Purpose: serialize readings as JSON Lines and read or transport them over
standard streams or TCP.
Role: provides the Python simulator's input/output boundary for local and
networked integration testing.
Original author: Sean Morgan.
"""

import json
import socket
import sys
from typing import Iterable, TextIO

from .telemetry import SensorReading


def transmit_json_lines(readings: Iterable[SensorReading], output: TextIO = sys.stdout) -> int:
    count = 0
    for reading in readings:
        json.dump(reading.to_dict(), output, separators=(",", ":"))
        output.write("\n")
        count += 1
    output.flush()
    return count


def receive_json_lines(input_stream: TextIO = sys.stdin) -> Iterable[SensorReading]:
    for line_number, line in enumerate(input_stream, start=1):
        if not line.strip():
            continue
        try:
            record = json.loads(line)
            yield SensorReading.from_dict(record)
        except json.JSONDecodeError as exc:
            raise ValueError(f"line {line_number}: invalid JSON") from exc
        except ValueError as exc:
            raise ValueError(f"line {line_number}: {exc}") from exc


def send_tcp(readings: Iterable[SensorReading], host: str, port: int) -> int:
    if not isinstance(port, int) or isinstance(port, bool) or not 1 <= port <= 65535:
        raise ValueError("port must be between 1 and 65535")

    count = 0
    with socket.create_connection((host, port), timeout=10.0) as connection:
        with connection.makefile("w", encoding="utf-8") as stream:
            count = transmit_json_lines(readings, stream)
    return count


def receive_tcp(host: str, port: int) -> list[SensorReading]:
    if not isinstance(port, int) or isinstance(port, bool) or not 1 <= port <= 65535:
        raise ValueError("port must be between 1 and 65535")

    readings = []
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as server:
        server.setsockopt(socket.IPPROTO_TCP, socket.SO_REUSEADDR, 1)
        server.bind((host, port))
        server.listen(1)
        connection, _ = server.accept()
        with connection:
            with connection.makefile("r", encoding="utf-8") as stream:
                readings.extend(receive_json_lines(stream))
    return readings
