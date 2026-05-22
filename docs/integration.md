# Integration Guide

This project is structured so the `.proto` file is the single ICD source for both embedded C++ firmware and Python GUI/tools.

## CMake Ownership Models

### This Project Owns Pigweed

Use this when the repository has the `pigweed/` submodule checked out:

```sh
source pigweed/activate.sh
cmake -S . -B build -G Ninja
cmake --build build --target pigweed_icd_codegen
```

`PIGWEED_ROOT` defaults to `./pigweed`, and `cmake/PigweedIcd.cmake` adds Pigweed with `add_subdirectory()`.

### Parent Project Owns Pigweed

Use this when a larger firmware repository already controls the Pigweed revision and backend choices:

```cmake
add_subdirectory(path/to/pigweed)
set(PIGWEED_ICD_BUILD_EXAMPLE OFF CACHE BOOL "")
add_subdirectory(path/to/pigweedtest)

target_link_libraries(firmware_target PRIVATE pigweed_icd)
```

In this mode, the parent project should configure board-specific Pigweed backends before targets that depend on them are built.

## Embedded C++ Path

The embedded side uses Pigweed protobuf generation:

```cmake
pw_proto_library(pigweed_icd.device_control_proto
  SOURCES
    proto/device_control.proto
)
```

That creates the generated C++ target:

```cmake
pigweed_icd.device_control_proto.pwpb
```

The public `pigweed_icd` interface target links that generated target and the Pigweed runtime pieces needed by the example:

```cmake
target_link_libraries(firmware_target PRIVATE pigweed_icd)
```

Firmware code can then include:

```cpp
#include "proto/device_control.pwpb.h"
```

Use `src/generated_main.cc` as the integration reference. It shows how to encode a command into caller-owned memory and decode it from a `pw::stream::Reader`.

## Python GUI Path

The GUI side uses standard Python protobuf generation:

```sh
cmake --build build --target pigweed_icd_python_proto
```

The generated module is:

```text
build/generated/python/device_control_pb2.py
```

A GUI can use it by adding the generated directory to `PYTHONPATH`, packaging it with the GUI, or copying it into the GUI source tree during release packaging.

```python
import device_control_pb2

command = device_control_pb2.DeviceCommand(
    sequence_id=42,
    type=device_control_pb2.COMMAND_TYPE_SET_LED,
)
command.set_led.led = device_control_pb2.LED_GREEN
frame = command.SerializeToString()
```

Use `tools/gui_example.py` as the Python reference.

## Backend Notes

This demo configures host assert backends when it adds Pigweed itself:

```cmake
pw_set_backend(pw_assert.check pw_assert.print_and_abort_check_backend)
pw_set_backend(pw_assert.assert pw_assert.print_and_abort_assert_backend)
```

That is correct for a Linux desktop demo. A real embedded target should replace these with board-appropriate backends, often in the parent project's toolchain or board CMake file.

## Compatibility Notes

- Add new protobuf fields with new field numbers.
- Do not reuse deleted field numbers.
- Keep enum value `0` as the default/unspecified value.
- Validate semantic rules, such as `brightness_percent <= 100`, in application code.
- Keep the embedded and GUI generated code tied to the same `.proto` revision.
