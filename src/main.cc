#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>

#include "icd/device_control_fields.h"
#include "pw_protobuf/encoder.h"
#include "pw_protobuf/stream_decoder.h"
#include "pw_result/result.h"
#include "pw_span/span.h"
#include "pw_status/status.h"
#include "pw_status/try.h"
#include "pw_stream/memory_stream.h"

namespace {

using example::icd::CommandType;
using example::icd::Led;

pw::Status EncodeSetLedCommand(pw::protobuf::StreamEncoder& encoder) {
  // This manual encoder uses numeric field IDs from the ICD. It is useful when
  // you want to understand the wire format or write very small custom handlers.
  PW_TRY(encoder.WriteUint32(example::icd::field::kDeviceCommandSequenceId, 42));
  PW_TRY(encoder.WriteUint32(example::icd::field::kDeviceCommandType,
                             static_cast<uint32_t>(CommandType::kSetLed)));

  // Field 3 is the set_led oneof payload. Protobuf nested messages are encoded
  // as length-delimited fields containing their own field/value pairs.
  return encoder.WriteNestedMessage(
      example::icd::field::kDeviceCommandSetLed,
      [](pw::protobuf::StreamEncoder& set_led) -> pw::Status {
        PW_TRY(set_led.WriteUint32(example::icd::field::kSetLedLed,
                                   static_cast<uint32_t>(Led::kGreen)));
        PW_TRY(set_led.WriteBool(example::icd::field::kSetLedEnabled, true));
        return set_led.WriteUint32(
            example::icd::field::kSetLedBrightnessPercent, 75);
      });
}

void DecodeAndPrint(pw::ConstByteSpan frame) {
  // MemoryReader adapts a byte buffer into pw_stream::Reader. On hardware this
  // reader could be backed by a UART, flash, RPC channel, or another transport.
  pw::stream::MemoryReader reader(frame);
  pw::protobuf::StreamDecoder decoder(reader, frame.size());

  // Manual decoding switches on field numbers. Unknown fields are ignored here,
  // which is the usual forward-compatible protobuf behavior.
  while (decoder.Next().ok()) {
    pw::Result<uint32_t> field = decoder.FieldNumber();
    if (!field.ok()) {
      break;
    }

    switch (*field) {
      case example::icd::field::kDeviceCommandSequenceId: {
        pw::Result<uint32_t> value = decoder.ReadUint32();
        if (value.ok()) {
          std::printf("sequence_id: %u\n", static_cast<unsigned>(*value));
        }
        break;
      }
      case example::icd::field::kDeviceCommandType: {
        pw::Result<uint32_t> value = decoder.ReadUint32();
        if (value.ok()) {
          std::printf("type: %u\n", static_cast<unsigned>(*value));
        }
        break;
      }
      case example::icd::field::kDeviceCommandSetLed: {
        // Nested payload bytes are decoded with a nested StreamDecoder.
        pw::protobuf::StreamDecoder set_led = decoder.GetNestedDecoder();
        while (set_led.Next().ok()) {
          pw::Result<uint32_t> nested_field = set_led.FieldNumber();
          if (!nested_field.ok()) {
            break;
          }

          if (*nested_field == example::icd::field::kSetLedLed) {
            pw::Result<uint32_t> value = set_led.ReadUint32();
            if (value.ok()) {
              std::printf("set_led.led: %u\n", static_cast<unsigned>(*value));
            }
          } else if (*nested_field == example::icd::field::kSetLedEnabled) {
            pw::Result<bool> value = set_led.ReadBool();
            if (value.ok()) {
              std::printf("set_led.enabled: %s\n", *value ? "true" : "false");
            }
          } else if (*nested_field ==
                     example::icd::field::kSetLedBrightnessPercent) {
            pw::Result<uint32_t> value = set_led.ReadUint32();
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
  // The buffer size is the maximum encoded frame this demo will produce. In an
  // embedded product, make this part of the transport/ICD sizing contract.
  pw::protobuf::MemoryEncoder encoder(
      pw::ByteSpan(buffer.data(), buffer.size()));

  pw::Status status = EncodeSetLedCommand(encoder);
  if (!status.ok()) {
    std::printf("encode failed: %d\n", static_cast<int>(status.code()));
    return 1;
  }

  // status_with_size() returns the final encoded length. Only these bytes should
  // be sent over the transport.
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
