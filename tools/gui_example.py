#!/usr/bin/env python3
"""Example GUI-side use of the generated Python protobuf module.

The embedded C++ side uses Pigweed's generated .pwpb.h header. A desktop GUI
normally uses Google's standard Python protobuf runtime generated from the same
.proto file. Both sides serialize the same wire bytes.
"""

import argparse
import sys
from pathlib import Path


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "--generated-dir",
        type=Path,
        default=Path("build/generated/python"),
        help="Directory passed to protoc --python_out.",
    )
    return parser.parse_args()


def main() -> int:
    args = parse_args()

    # CMake writes device_control_pb2.py to build/generated/python by default.
    # A real GUI can add that directory to PYTHONPATH, package it, or copy it
    # into the GUI source tree as part of a release process.
    sys.path.insert(0, str(args.generated_dir.resolve()))

    import device_control_pb2  # pylint: disable=import-outside-toplevel

    # This mirrors the generated C++ demo: build a DeviceCommand that selects the
    # set_led oneof payload, then serialize it for transport.
    command = device_control_pb2.DeviceCommand(
        sequence_id=42,
        type=device_control_pb2.COMMAND_TYPE_SET_LED,
    )
    command.set_led.led = device_control_pb2.LED_GREEN
    command.set_led.enabled = True
    command.set_led.brightness_percent = 75

    frame = command.SerializeToString()
    print(f"encoded bytes: {len(frame)}")
    print(f"encoded hex: {frame.hex()}")

    # ParseFromString is what the GUI would use for frames received back from a
    # device or simulator. The field names come directly from the ICD .proto.
    decoded = device_control_pb2.DeviceCommand()
    decoded.ParseFromString(frame)
    print(f"sequence_id: {decoded.sequence_id}")
    print(f"type: {device_control_pb2.CommandType.Name(decoded.type)}")
    print(f"payload: {decoded.WhichOneof('payload')}")
    print(f"set_led.led: {device_control_pb2.Led.Name(decoded.set_led.led)}")
    print(f"set_led.enabled: {decoded.set_led.enabled}")
    print(f"set_led.brightness_percent: {decoded.set_led.brightness_percent}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
