# Pigweed Protobuf ICD Example

This is a small example project that uses Pigweed's `pw_protobuf` and CMake to define, build, encode, and decode a protobuf-based interface control document (ICD).

The ICD lives in `proto/device_control.proto`. CMake generates Pigweed C++ headers for embedded code and standard Python protobuf modules for GUI/tooling code.

## Requirements

- CMake 3.20 or newer
- A C++20 compiler
- Python 3
- A Pigweed checkout, either at `pigweed/` as a submodule or provided with `PIGWEED_ROOT`
- `protoc` available through your Pigweed environment or on `PATH`

## Layout

- `proto/device_control.proto`: the wire contract for commands and status messages
- `include/icd/device_control_fields.h`: field-number constants used by the manual encoder/decoder example
- `src/main.cc`: manual encode/decode demo using `pw::protobuf::MemoryEncoder` and `pw::protobuf::StreamDecoder`
- `src/generated_main.cc`: typed encode/decode demo using the generated Pigweed `.pwpb.h` C++ header
- `tools/gui_example.py`: Python-side example using the generated `device_control_pb2.py` module
- `cmake/PigweedIcd.cmake`: helper for standalone and embedded CMake usage
- `docs/icd.md`: human-readable ICD notes
- `docs/integration.md`: how to reuse the CMake and generated-code pattern

## Configure And Build Standalone

If the Pigweed submodule is present at `pigweed/`, configure directly:

```sh
source pigweed/activate.sh
cmake -S . -B build -G Ninja
cmake --build build --target pigweed_icd_demo
```

The project disables Pigweed's `--experimental_editions` protoc flag by default so it works with common distro `protoc` versions such as Ubuntu's `3.21.12`. If you use a newer protobuf compiler and need editions support, configure with `-DPIGWEED_ICD_DISABLE_PROTOBUF_EDITIONS=OFF`.

Or point CMake at another local Pigweed checkout:

```sh
cmake -S . -B build -DPIGWEED_ROOT=/path/to/pigweed
cmake --build build --target pigweed_icd_demo
```

If `PW_ROOT` is already set, `PIGWEED_ROOT` can be omitted:

```sh
export PW_ROOT=/path/to/pigweed
cmake -S . -B build
cmake --build build --target pigweed_icd_demo
```

Run the demo:

```sh
./build/pigweed_icd_demo
```

Run the generated C++ demo:

```sh
cmake --build build --target pigweed_icd_generated_demo
./build/pigweed_icd_generated_demo
```

Expected output is similar to:

```text
encoded bytes: 12
sequence_id: 42
type: 1
set_led.led: 2
set_led.enabled: true
set_led.brightness_percent: 75
```

## Use In An Existing CMake Project

See `docs/integration.md` for a more complete integration guide.

If your parent project already adds Pigweed, add this project normally:

```cmake
add_subdirectory(path/to/pigweed)
add_subdirectory(path/to/pigweed-protobuf-icd-example)

target_link_libraries(your_target PRIVATE pigweed_icd)
```

If your parent project does not add Pigweed, pass `PIGWEED_ROOT` before adding this project:

```cmake
set(PIGWEED_ROOT "/path/to/pigweed" CACHE PATH "")
add_subdirectory(path/to/pigweed-protobuf-icd-example)

target_link_libraries(your_target PRIVATE pigweed_icd)
```

Disable the demo executable when embedding the library only:

```cmake
set(PIGWEED_ICD_BUILD_EXAMPLE OFF CACHE BOOL "")
add_subdirectory(path/to/pigweed-protobuf-icd-example)
```

## Generated Protobuf Target

`pw_proto_library()` creates Pigweed protobuf codegen targets for the schema. This project links the interface target `pigweed_icd` against the generated embedded C++ target:

```cmake
pigweed_icd.device_control_proto.pwpb
```

The generated C++ header is produced under:

```text
build/pigweed_icd.device_control_proto/pwpb/proto/device_control.pwpb.h
```

Include it from embedded C++ code as:

```cpp
#include "proto/device_control.pwpb.h"
```

Build only generated code outputs with:

```sh
cmake --build build --target pigweed_icd_codegen
```

Or build only the Pigweed C++ protobuf output with:

```sh
cmake --build build --target pigweed_icd_cpp_codegen
```

## Python GUI Protobuf

CMake also runs `protoc --python_out` for GUI/tooling use when `PIGWEED_ICD_GENERATE_PYTHON` is enabled. The generated module is produced under:

```text
build/generated/python/device_control_pb2.py
```

Build only the Python protobuf module with:

```sh
cmake --build build --target pigweed_icd_python_proto
```

Run the Python example:

```sh
python3 tools/gui_example.py --generated-dir build/generated/python
```

Disable Python generation if an embedded-only build does not need it:

```sh
cmake -S . -B build -G Ninja -DPIGWEED_ICD_GENERATE_PYTHON=OFF
```

## Notes

- Field numbers in `proto/device_control.proto` are the ICD wire contract. Rename fields if needed, but do not change or reuse field numbers after publishing them.
- This project sets Pigweed's host `pw_assert` backends in CMake when it adds Pigweed itself, so a separate Pigweed toolchain file is not required for the demo.
- `src/main.cc` keeps the encoder/decoder manual so it is easy to inspect the wire contract. `src/generated_main.cc` shows the generated C++ API that embedded firmware should normally use.
- The project defaults to a `pigweed/` submodule, but `PIGWEED_ROOT` can point at a Pigweed checkout managed by a larger parent project.
