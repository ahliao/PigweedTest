# Device Control ICD

This document summarizes the example wire contract defined in `proto/device_control.proto`.

## Transport Assumption

The protobuf message is the payload of a transport frame. Framing, checksums, retries, and authentication are intentionally out of scope for this example.

## Command Message

`DeviceCommand` is the command sent to the device.

| Field | Number | Type | Required By Policy | Description |
| --- | ---: | --- | --- | --- |
| `sequence_id` | 1 | `uint32` | Yes | Host-generated ID echoed by responses. |
| `type` | 2 | `CommandType` | Yes | Command discriminator. |
| `set_led` | 3 | `SetLed` | For `COMMAND_TYPE_SET_LED` | LED command payload. |
| `get_status` | 4 | `GetStatus` | For `COMMAND_TYPE_GET_STATUS` | Status request payload. |

## Set LED Payload

| Field | Number | Type | Range | Description |
| --- | ---: | --- | --- | --- |
| `led` | 1 | `Led` | `LED_RED`, `LED_GREEN`, `LED_BLUE` | LED to control. |
| `enabled` | 2 | `bool` | `true` or `false` | Whether the LED should be on. |
| `brightness_percent` | 3 | `uint32` | `0..100` | Brightness level. Receivers should reject values over 100. |

## Status Response

`DeviceStatus` demonstrates a response shape. The demo only encodes and decodes `DeviceCommand` to keep the example small.

| Field | Number | Type | Description |
| --- | ---: | --- | --- |
| `sequence_id` | 1 | `uint32` | Matches the command sequence ID. |
| `ready` | 2 | `bool` | Device is ready to accept commands. |
| `uptime_seconds` | 3 | `uint32` | Device uptime. |
| `faults` | 4 | `repeated Fault` | Optional fault list. |

## Compatibility Rules

- Add new fields with new numbers.
- Do not reuse deleted field numbers.
- Keep enum value `0` as the unspecified/default value.
- Treat unknown fields as forward-compatible extensions.
- Validate semantic ranges, such as `brightness_percent <= 100`, outside protobuf decoding.
