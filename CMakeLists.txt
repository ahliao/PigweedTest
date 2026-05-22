cmake_minimum_required(VERSION 3.20)

project(pigweed_protobuf_icd_example LANGUAGES CXX)

# This file is intentionally usable in two modes:
# 1. Standalone: this project owns the Pigweed submodule at ./pigweed.
# 2. Embedded: a parent firmware project adds this directory and links pigweed_icd.
option(PIGWEED_ICD_BUILD_EXAMPLE "Build the Pigweed protobuf ICD example executable" ON)
option(PIGWEED_ICD_GENERATE_PYTHON "Generate Python protobuf modules for GUI tooling" ON)
option(PIGWEED_ICD_DISABLE_PROTOBUF_EDITIONS "Do not pass --experimental_editions to protoc" ON)
set(PIGWEED_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/pigweed" CACHE PATH "Path to a Pigweed checkout. Defaults to this project's pigweed submodule.")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(cmake/PigweedIcd.cmake)

# Adds Pigweed if the parent project has not already done so, configures the
# small set of host backends needed for this demo, and imports pw_proto_library.
pigweed_icd_add_pigweed()

# Some distro protoc versions do not understand --experimental_editions. Pigweed
# passes that flag by default in newer revisions, so keep this example portable.
if(PIGWEED_ICD_DISABLE_PROTOBUF_EDITIONS)
  set(pw_protobuf_compiler_GENERATE_PROTOS_ARGS
      "--no-experimental-editions"
      CACHE STRING "Extra arguments passed to Pigweed's generate_protos.py" FORCE)
endif()

# Pigweed's protobuf compiler target. This generates the embedded C++ header:
#   build/pigweed_icd.device_control_proto/pwpb/proto/device_control.pwpb.h
# Link against pigweed_icd.device_control_proto.pwpb if you only need codegen.
pw_proto_library(pigweed_icd.device_control_proto
  SOURCES
    proto/device_control.proto
)

# Convenience target for firmware builds that want generated Pigweed C++ only.
add_custom_target(pigweed_icd_cpp_codegen)
add_dependencies(pigweed_icd_cpp_codegen pigweed_icd.device_control_proto.pwpb)

if(PIGWEED_ICD_GENERATE_PYTHON)
  find_program(PIGWEED_ICD_PROTOC protoc REQUIRED)

# Standard Python protobuf generation for desktop GUI/tools. This intentionally
# uses protoc directly, not pw_protobuf, because Python applications normally use
# Google's protobuf runtime and the generated *_pb2.py module.
  set(PIGWEED_ICD_PYTHON_OUT_DIR "${CMAKE_BINARY_DIR}/generated/python")
  set(PIGWEED_ICD_PYTHON_PROTO
      "${PIGWEED_ICD_PYTHON_OUT_DIR}/device_control_pb2.py")

  add_custom_command(
    OUTPUT
      "${PIGWEED_ICD_PYTHON_PROTO}"
    COMMAND
      "${CMAKE_COMMAND}" -E make_directory "${PIGWEED_ICD_PYTHON_OUT_DIR}"
    COMMAND
      "${PIGWEED_ICD_PROTOC}"
      "--proto_path=${CMAKE_CURRENT_SOURCE_DIR}/proto"
      "--python_out=${PIGWEED_ICD_PYTHON_OUT_DIR}"
      "${CMAKE_CURRENT_SOURCE_DIR}/proto/device_control.proto"
    DEPENDS
      "${CMAKE_CURRENT_SOURCE_DIR}/proto/device_control.proto"
    COMMENT
      "Generating Python protobuf module for device_control.proto"
    VERBATIM
  )

# ALL keeps the Python module in sync during normal builds. Disable with
# -DPIGWEED_ICD_GENERATE_PYTHON=OFF for embedded-only build configurations.
  add_custom_target(pigweed_icd_python_proto ALL
    DEPENDS
      "${PIGWEED_ICD_PYTHON_PROTO}"
  )
endif()

# Aggregate target for CI or developers who only want to refresh generated code.
add_custom_target(pigweed_icd_codegen)
add_dependencies(pigweed_icd_codegen pigweed_icd_cpp_codegen)
if(TARGET pigweed_icd_python_proto)
  add_dependencies(pigweed_icd_codegen pigweed_icd_python_proto)
endif()

# Public interface target for consumers. Existing firmware projects should link
# this target to get include paths, generated C++ protobuf headers, and Pigweed
# runtime dependencies without copying the details into their own CMake files.
add_library(pigweed_icd INTERFACE)
target_include_directories(pigweed_icd INTERFACE include)
target_link_libraries(pigweed_icd INTERFACE
  pigweed_icd.device_control_proto.pwpb
  pw_protobuf
  pw_span
  pw_status
  pw_stream
)

if(PIGWEED_ICD_BUILD_EXAMPLE)
# Manual streaming example: useful for seeing the raw field numbers in action.
  add_executable(pigweed_icd_demo src/main.cc)
  target_link_libraries(pigweed_icd_demo PRIVATE pigweed_icd)

# Generated C++ example: this is the better template for embedded firmware.
  add_executable(pigweed_icd_generated_demo src/generated_main.cc)
  target_link_libraries(pigweed_icd_generated_demo PRIVATE pigweed_icd)
endif()
