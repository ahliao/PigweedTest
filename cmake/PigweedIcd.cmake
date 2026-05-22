include_guard(GLOBAL)

# Configure enough Pigweed backends for a host-side demo. Real embedded targets
# usually set these in a board/toolchain CMake file instead. The assert backend
# is needed because pw_protobuf uses PW_CHECK/PW_ASSERT internally.
function(pigweed_icd_set_host_backends)
  if(NOT COMMAND pw_set_backend)
    include("${PIGWEED_ROOT}/pw_build/pigweed.cmake")
  endif()

  include("${PIGWEED_ROOT}/pw_assert/backend.cmake")
  pw_set_backend(pw_assert.check pw_assert.print_and_abort_check_backend)
  pw_set_backend(pw_assert.assert pw_assert.print_and_abort_assert_backend)
endfunction()

# Adds Pigweed for standalone builds, but stays out of the way if a parent
# project already added Pigweed. This lets the same ICD library be reused by a
# larger firmware repository without forcing a second Pigweed checkout.
function(pigweed_icd_add_pigweed)
  if(TARGET pw_protobuf)
    if(NOT COMMAND pw_proto_library)
      if(NOT DEFINED ENV{PW_ROOT})
        message(FATAL_ERROR "Pigweed is present, but pw_proto_library is unavailable. Set PW_ROOT or PIGWEED_ROOT so pw_protobuf_compiler/proto.cmake can be included.")
      endif()
      include("$ENV{PW_ROOT}/pw_protobuf_compiler/proto.cmake")
    endif()
    return()
  endif()

  if(PIGWEED_ROOT STREQUAL "")
    if(DEFINED ENV{PW_ROOT})
      set(PIGWEED_ROOT "$ENV{PW_ROOT}")
    else()
      message(FATAL_ERROR "Set -DPIGWEED_ROOT=/path/to/pigweed or add Pigweed before this project in your parent CMake build.")
    endif()
  endif()

  get_filename_component(PIGWEED_ROOT "${PIGWEED_ROOT}" ABSOLUTE)
  if(NOT EXISTS "${PIGWEED_ROOT}/pw_protobuf_compiler/proto.cmake")
    message(FATAL_ERROR "PIGWEED_ROOT does not look like a Pigweed checkout: ${PIGWEED_ROOT}")
  endif()

# Pigweed's CMake scripts expect PW_ROOT. Set it from PIGWEED_ROOT so callers can
# use a normal CMake cache variable instead of relying on their shell env.
  set(ENV{PW_ROOT} "${PIGWEED_ROOT}")
  pigweed_icd_set_host_backends()
  add_subdirectory("${PIGWEED_ROOT}" "${CMAKE_BINARY_DIR}/pigweed" EXCLUDE_FROM_ALL)
  include("${PIGWEED_ROOT}/pw_protobuf_compiler/proto.cmake")
endfunction()
