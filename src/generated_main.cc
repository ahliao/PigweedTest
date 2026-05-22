#include <array>
#include <cstddef>
#include <cstdio>

#include "proto/device_control.pwpb.h"
#include "pw_result/result.h"
#include "pw_span/span.h"
#include "pw_status/status.h"
#include "pw_status/try.h"
#include "pw_stream/memory_stream.h"

namespace {

// Generated pw_protobuf APIs live in the package namespace from the .proto file
// with an extra pwpb namespace. This keeps embedded code tied to field names and
// enum names instead of hand-written field-number constants.
namespace pwpb = example::icd::v1::pwpb;

pw::Status EncodeSetLedCommand(pwpb::DeviceCommand::MemoryEncoder& encoder) {
  // MemoryEncoder writes directly into caller-owned storage. This is the common
  // embedded pattern: no heap allocation and an explicit max frame size.
  PW_TRY(encoder.WriteSequenceId(42));
  PW_TRY(encoder.WriteType(pwpb::CommandType::kSetLed));

  // oneof payloads are emitted as nested messages. The generated API wraps the
  // field number and casts the nested encoder to the SetLed-specific type.
  return encoder.WriteSetLedMessage(
      [](pwpb::SetLed::StreamEncoder& set_led) -> pw::Status {
        PW_TRY(set_led.WriteLed(pwpb::Led::kGreen));
        PW_TRY(set_led.WriteEnabled(true));
        return set_led.WriteBrightnessPercent(75);
      });
}

void DecodeAndPrint(pw::ConstByteSpan frame) {
  // The decoder reads from a pw_stream::Reader. MemoryReader is convenient for
  // tests and host tools; firmware can use any pw_stream implementation.
  pw::stream::MemoryReader reader(frame);
  pwpb::DeviceCommand::StreamDecoder decoder(reader, frame.size());

  // StreamDecoder is forward-only. Call Next(), inspect the current field, then
  // consume it with the generated Read* helper for that field.
  while (decoder.Next().ok()) {
    pw::Result<pwpb::DeviceCommand::Fields> field = decoder.Field();
    if (!field.ok()) {
      break;
    }

    switch (*field) {
      case pwpb::DeviceCommand::Fields::kSequenceId: {
        pw::Result<uint32_t> value = decoder.ReadSequenceId();
        if (value.ok()) {
          std::printf("sequence_id: %u\n", static_cast<unsigned>(*value));
        }
        break;
      }
      case pwpb::DeviceCommand::Fields::kType: {
        pw::Result<pwpb::CommandType> value = decoder.ReadType();
        if (value.ok()) {
          std::printf("type: %s\n", pwpb::CommandTypeToString(*value));
        }
        break;
      }
      case pwpb::DeviceCommand::Fields::kSetLed: {
        // Nested messages get their own decoder scoped to the payload bytes.
        pwpb::SetLed::StreamDecoder set_led = decoder.GetSetLedDecoder();
        while (set_led.Next().ok()) {
          pw::Result<pwpb::SetLed::Fields> nested_field = set_led.Field();
          if (!nested_field.ok()) {
            break;
          }

          if (*nested_field == pwpb::SetLed::Fields::kLed) {
            pw::Result<pwpb::Led> value = set_led.ReadLed();
            if (value.ok()) {
              std::printf("set_led.led: %s\n", pwpb::LedToString(*value));
            }
          } else if (*nested_field == pwpb::SetLed::Fields::kEnabled) {
            pw::Result<bool> value = set_led.ReadEnabled();
            if (value.ok()) {
              std::printf("set_led.enabled: %s\n", *value ? "true" : "false");
            }
          } else if (*nested_field == pwpb::SetLed::Fields::kBrightnessPercent) {
            pw::Result<uint32_t> value = set_led.ReadBrightnessPercent();
            if (value.ok()) {
              std::printf("set_led.brightness_percent: %u\n",
                          static_cast<unsigned>(*value));
            }
          }
        }
        break;
      }
      default:
        break;
    }
  }
}

}  // namespace

int main() {
  std::array<std::byte, 64> buffer{};
  pwpb::DeviceCommand::MemoryEncoder encoder(
      pw::ByteSpan(buffer.data(), buffer.size()));

  pw::Status status = EncodeSetLedCommand(encoder);
  if (!status.ok()) {
    std::printf("encode failed: %d\n", static_cast<int>(status.code()));
    return 1;
  }

  // status_with_size() finalizes the encoder and reports how many bytes are in
  // the frame. Those bytes are what a transport would send to the GUI/device.
  pw::StatusWithSize result = encoder.status_with_size();
  if (!result.ok()) {
    std::printf("encode finalization failed: %d\n",
                static_cast<int>(result.status().code()));
    return 1;
  }

  pw::ConstByteSpan frame(encoder.data(), result.size());
  std::printf("encoded bytes: %u\n", static_cast<unsigned>(frame.size()));
  DecodeAndPrint(frame);
  return 0;
}
