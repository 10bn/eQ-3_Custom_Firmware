# Controller experiment

This directory contains C99 decision logic. It has no hardware entry point, wireless
transport, pins, timers, EEPROM access or motor driver. Only the test suite builds
a simulated STM8 program. Start with `make demo` in the repository root.

## Time and inputs

The caller serializes events. Call `trv_advance` with elapsed **whole seconds** before
processing new inputs. Keep fractional time in the caller, use a monotonic clock that
includes sleep and schedule a wake at the next expiry. A future target port must do
this even during radio silence. No background clock exists in the model.

1. Initialize with `trv_init`. Provide fresh local temperature and independent, valid
   position feedback before requesting motion. Raw 0–255 is mapped to the nearest percent.
2. Temperatures and setpoints use signed hundredths of a degree Celsius. A room reading
   is optional. Inputs outside −40 to +80 °C invalidate their sample. This is a sanity
   check, not an electrical sensor calibration.
3. `trv_direct` accepts integral percentages in [0, 100] and 1–900 s. Only a trusted
   caller may grant a fresh request. Reject out-of-range values before narrowing.
   Invalid requests do not change or extend the current request. Call `trv_cancel` on
   known controller loss or operator cancellation. A silent loss is bounded by expiry.
4. `trv_read` reports the selected mode, desired opening and last valid position estimate.
   The sentinel `TRV_UNKNOWN` (255) in a **percentage output** means unavailable.
   Never send it to an actuator. A raw **input** of 255 instead means fully open.
5. Loss of local data or position confidence inhibits movement. A future fault handler
   must explicitly invalidate failed measurements immediately and stop the drive.
   An inhibited request cannot protect against a physically stuck valve.

## Model policy in descending priority

| Priority | Condition | Result |
|---|---|---|
| 1 | No fresh local measurement or actuator feedback | No demand, fault indication |
| 2 | Any fresh sensor at or below 5 °C | Demand 100%. Clear when all fresh sensors reach 7 °C. |
| 3 | One of two contacts reports open, or standby | Demand 0%. Each contact has independent state. |
| 4 | Active direct request | Use its percentage for the remainder of its lifetime. |
| 5 | Fresh external sensor | Calculate from the room reading. |
| 6 | Otherwise | Calculate from the local sensor. |

Local readings, external readings and position estimates each expire after 300 s.
For a periodically reporting contact an open sample expires after 600 s. This fallback
can resume heating after a missing update. For a trigger-based sender an open event
persists until an explicit close or a reset. Missing a close can leave heating reduced.
The test uses the BTHome trigger bit to distinguish senders. Verify each device's
actual reporting interval and provide a local override before deployment.
An accepted opening, frost,
fault, setpoint edit, explicit cancellation or restart invalidates the direct request.
Recovery never replays it.

Default setpoint 20 °C, adjustable from 5 to 30 °C. The provisional proportional
reference requests 50 percentage points per degree below target, clipped to 0–100%
and rounded to the nearest point. It has no integral state. All constants are for
testing. Thermal stability, drift, deadband, battery use and frost performance on a
real radiator remain unmeasured.

## Room events and radio boundary

- [BTHome v2](https://bthome.io/format/) samples start at the on-air service UUID
  `D2 FC`. The parser accepts device-info bytes `40` and `44`. It handles a single
  temperature (`02` or `45`) or contact (`11`, `1A`, `2D`). Packet ID is optional.
  Known battery, humidity, voltage, light, vibration and rotation fields can accompany
  a reading. Unsupported, ambiguous, repeated, unordered and truncated objects fail closed.
  The parser accepts only the unencrypted subset. It makes no claim about the sender.
- [Room changes](group.h) are in-memory test events. Each carries a room, revision,
  writer ID, target and standby flag. An edit increments the revision. The greater
  revision wins, with writer ID breaking ties. A duplicate cannot cancel a later
  direct request. Peers share a target and standby state. They can ask for different
  openings. Exhausting the revision counter blocks further edits until reinitialization.
- Neither model implements pairing, trust, replay protection, clock recovery, persistent
  revision state or packet delivery. Room numbers and packet IDs confer no authority.
  A restart loses revision history. Keep real inputs disconnected until a trusted
  transport can bind each source to a role, detect stale data and recover after resets.
  The existing radio only forwards documented commands. New BLE behaviour needs its own
  validation, including a power budget. No wire format for a valve write is claimed here.
