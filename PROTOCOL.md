# Reading a recorded UART trace

[First check without instruments](docs/first-check.md) · [Pinout](HARDWARE.md)

This is optional work for a later bench session. The analyzer accepts a **local CSV file**
and never opens a serial port. No changes to Bluetooth pairing, firmware or heating are needed.
Do not connect a programmer or attach power through a probe.

## Four channels

The mapping below follows [the documented chip-to-chip link](https://github.com/dbuezas/eq3-custom-fw/blob/192f96585e10f177711dfa5b1ed52d553436bed9/HARDWARE.md#the-link-between-the-two-chips).
Check ground, board revision, operating voltage and input limits before using any measuring equipment.
Only use high-impedance inputs, with no pull-ups or driven signals. Start and finish in idle.

| CSV channel | IC1 pin | Meaning |
|---|---|---|
| Channel 0 | PA2 · 3 | STM8 sends data |
| Channel 1 | PA3 · 4 | Radio sends data |
| Channel 2 | PE7 · 48 | STM8 wakes radio |
| Channel 3 | PE6 · 47 | Radio wakes STM8 |

Record digital changes at 1 MHz or faster. Export a comma-separated initial state,
each edge and a final idle state in seconds. Use `time_s,PA2,PA3,PE7,PE6` or
`Time [s],Channel 0,Channel 1,Channel 2,Channel 3`. Named pin columns may be reordered.
Timestamps must increase. Give all four levels as 0 or 1 on each line.

```sh
python3 -B tools/capture.py captures/edges.csv
```

The two directions use idle-high serial at 9600 baud, 8N1. A normal packet starts with
`FD`. Its last two unescaped bytes hold a big-endian CRC-16 over the payload (polynomial
`8005`, initial value `FFFF`, no reflection or final XOR). `FC` escapes the following byte
by restoring its high bit. A new start or end of file closes the candidate frame.
The sender's wake interval must cover the entire transmission, including the last stop bit.
The analyzer allows 2 µs at the end for timestamp rounding.

Only a small set of messages produces output. The [status message](https://github.com/dbuezas/eq3-custom-fw/blob/192f96585e10f177711dfa5b1ed52d553436bed9/PROTOCOL.md)
contains a reported percentage. The extra telemetry frame used by David's firmware carries
a raw value from 0 to 255. A stock device might send no telemetry of this kind.
A display response tells us the size of the image. No device ID or complete payload is printed.

| Exit | Meaning |
|---|---|
| 0 | At least one recognized frame, no detected error |
| 1 | Missing recognized traffic, invalid packet, incomplete wake or framing error |
| 2 | Invalid input file or arguments |

A successful decode alone cannot validate a board. Check a value against the display or
a known event from the same interval. Keep raw recordings private. The decoder skips
unsupported well-formed messages and selected startup markers. It cannot certify every
possible message, measure the analog levels or determine how far the valve actually moved.
