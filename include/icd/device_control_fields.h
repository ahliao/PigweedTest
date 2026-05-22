#pragma once

#include <cstdint>

namespace example::icd {

enum class CommandType : uint32_t {
  kUnspecified = 0,
  kSetLed = 1,
  kGetStatus = 2,
};

enum class Led : uint32_t {
  kUnspecified = 0,
  kRed = 1,
  kGreen = 2,
  kBlue = 3,
};

namespace field {
inline constexpr uint32_t kDeviceCommandSequenceId = 1;
inline constexpr uint32_t kDeviceCommandType = 2;
inline constexpr uint32_t kDeviceCommandSetLed = 3;
inline constexpr uint32_t kSetLedLed = 1;
inline constexpr uint32_t kSetLedEnabled = 2;
inline constexpr uint32_t kSetLedBrightnessPercent = 3;
}  // namespace field

}  // namespace example::icd
