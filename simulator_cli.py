"""Command-line interface for the AeroWatch sensor telemetry simulator.

Purpose: parse generator and receiver options and coordinate simulator streams.
Role: user-facing entry point for JSON Lines and TCP telemetry demonstrations,
with custom sensor thresholds and anomaly scenarios.
Original author: Sean Morgan.
"""

import argparse
import json
import sys

from simulator.generator import generate_stream
from simulator.telemetry import SensorType
from simulator.transmission import receive_json_lines, receive_tcp, send_tcp, transmit_json_lines


def parse_types(value: str) -> tuple:
    names = [item.strip().upper() for item in value.split(",") if item.strip()]
    if not names:
        raise argparse.ArgumentTypeError("at least one sensor type is required")
    try:
        return tuple(SensorType(name) for name in names)
    except ValueError as exc:
        raise argparse.ArgumentTypeError(
            "sensor types must be TEMPERATURE,PRESSURE,VIBRATION,VOLTAGE"
        ) from exc


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description="Generate AeroWatch sensor telemetry")
    subcommands = parser.add_subparsers(dest="command", required=True)

    generate = subcommands.add_parser("generate", help="generate JSON Lines telemetry")
    generate.add_argument("--count", type=int, default=10)
    generate.add_argument("--interval", type=float, default=1.0)
    generate.add_argument("--seed", type=int)
    generate.add_argument("--scenario", choices=("normal", "abnormal", "mixed"), default="mixed")
    generate.add_argument("--anomaly-rate", type=float, default=0.15)
    generate.add_argument("--types", type=parse_types, default=tuple(SensorType))
    generate.add_argument(
        "--threshold",
        action="append",
        default=[],
        metavar="TYPE=LOW,HIGH",
        help="set a sensor threshold; repeat for multiple sensor types",
    )

    generate.add_argument("--host")
    generate.add_argument("--port", type=int)

    receive = subcommands.add_parser("receive", help="receive JSON Lines telemetry")
    receive.add_argument("--input", choices=("stdin", "tcp"), default="stdin")
    receive.add_argument("--host", default="127.0.0.1")
    receive.add_argument("--port", type=int)

    return parser


def main(argv=None) -> int:
    args = build_parser().parse_args(argv)
    try:
        if args.command == "generate":
            if (args.host is None) != (args.port is None):
                raise ValueError("--host and --port must be used together")
            thresholds = {}
            for threshold in args.threshold:
                try:
                    sensor_name, limits = threshold.split("=", 1)
                    low, high = (float(item.strip()) for item in limits.split(",", 1))
                    thresholds[SensorType(sensor_name.strip().upper())] = (low, high)
                except (TypeError, ValueError) as exc:
                    raise ValueError(
                        "threshold must use TYPE=LOW,HIGH "
                        "(TEMPERATURE,PRESSURE,VIBRATION,VOLTAGE)"
                    ) from exc
            readings = generate_stream(
                args.count,
                args.interval,
                args.seed,
                args.types,
                args.scenario,
                args.anomaly_rate,
                thresholds,
            )
            if args.host:
                sent = send_tcp(readings, args.host, args.port)
                print(f"Sent {sent} telemetry record(s) to {args.host}:{args.port}", file=sys.stderr)
            else:
                transmit_json_lines(readings)
        else:
            if args.input == "tcp":
                if args.port is None:
                    raise ValueError("--port is required for TCP receive")
                readings = receive_tcp(args.host, args.port)
                for reading in readings:
                    print(json.dumps(reading.to_dict(), separators=(",", ":")))
            else:
                received = list(receive_json_lines())
                for reading in received:
                    print(json.dumps(reading.to_dict(), separators=(",", ":")))
        return 0
    except (ValueError, OSError) as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
