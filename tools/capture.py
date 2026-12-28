#!/usr/bin/env python3
"""Read an offline four-channel edge export. Never open a serial port or emit raw frames."""
import argparse
from bisect import bisect_right
from collections import Counter
import csv
from dataclasses import dataclass
import math
from pathlib import Path
import sys

BIT = 1.0 / 9600
PINS = ("PA2", "PA3", "PE7", "PE6")
# STM8 data pin and matching sender wake pin
PAIRS = (("PA2", "PE7"), ("PA3", "PE6"))


class Invalid(ValueError):
    pass


def crc16(data):
    value = 0xffff
    for octet in data:
        value ^= octet << 8
        for _ in range(8):
            carry = value & 0x8000
            value = (value << 1) & 0xffff
            if carry:
                value ^= 0x8005
    return value


def unpack(wire):
    """Unescape one normal frame. Exclude special two-byte markers before calling."""
    if wire[:1] != b"\xfd":
        raise Invalid("start byte")
    out = bytearray()
    escaped = False
    for octet in wire[1:]:
        if octet == 0xfd:
            raise Invalid("unexpected start byte")
        if escaped:
            if octet >= 128:
                raise Invalid("invalid escape")
            out.append(128 | octet)
            escaped = False
        elif octet == 0xfc:
            escaped = True
        else:
            out.append(octet)
    if escaped or len(out) < 3:
        raise Invalid("truncated")
    if crc16(out[:-2]) != int.from_bytes(out[-2:], "big"):
        raise Invalid("CRC")
    return bytes(out[:-2])


def describe(pin, data):
    """Allowlist a small set of non-identifying messages, including stock status."""
    if pin == "PA3":
        if data[:1] == b"\x23":
            if len(data) != 2:
                raise Invalid("display request length")
            return "display request"
        return None
    if data.startswith(b"\x02\x01"):
        if len(data) != 15 or data[3] > 100:
            raise Invalid("status format")
        return f"status  target={data[5] / 2:g} C  reported={data[3]}%"
    if data.startswith(b"\x01\x23"):
        if len(data) != 15:
            raise Invalid("display length")
        return "display reply  13 bytes"
    if data[:1] == b"\x0b":
        if len(data) != 9 or data[1] != 7:
            raise Invalid("telemetry format")
        raw = int.from_bytes(data[2:4], "big")
        # No assumption about negative temperature encoding across radio versions.
        measured = f"{raw / 10:g} C" if raw < 0x8000 else "unverified"
        mv = int.from_bytes(data[5:7], "big")
        return (f"telemetry  sensor={measured}  target={data[4] / 2:g} C"
                f"  battery={mv} mV  position={data[7]}/255")
    if data[:1] == b"\x0c":
        if len(data) != 5 or data[1] != 3:
            raise Invalid("input event length")
        return "button or dial event"
    return None


@dataclass
class Signal:
    initial: int
    edges: list

    def level(self, t):
        return self.initial ^ (bisect_right(self.edges, t) & 1)

    def covers(self, start, end):
        # A high first sample does not prove a rising edge was captured.
        i = bisect_right(self.edges, start)
        if not i or not self.level(start) or i >= len(self.edges):
            return False
        # Allow two microseconds of timestamp quantization at the last stop bit.
        return self.edges[i] >= end - 2e-6


def read_edges(stream):
    rows = csv.reader(stream, skipinitialspace=True, strict=True)
    header = tuple(s.strip() for s in next(rows, ()))
    if len(header) != 5 or header[0] not in ("Time [s]", "time_s"):
        raise Invalid("expected time_s,PA2,PA3,PE7,PE6 in seconds")
    names = header[1:]
    if names == tuple(f"Channel {n}" for n in range(4)):
        names = PINS
    if set(names) != set(PINS):
        raise Invalid("expected four named pins or Channel 0 to Channel 3")
    signals = {}
    previous = None
    last = None
    for line, row in enumerate(rows, 2):
        levels = tuple(v.strip() for v in row[1:])
        if len(row) != 5 or not set(levels) <= {"0", "1"}:
            raise Invalid(f"invalid digital sample on row {line}")
        try:
            t = float(row[0])
        except ValueError:
            raise Invalid(f"invalid time on row {line}") from None
        if not math.isfinite(t) or (last is not None and t <= last):
            raise Invalid(f"timestamps must increase on row {line}")
        if previous is None:
            signals = {p: Signal(int(v), []) for p, v in zip(names, levels)}
            first = t
        else:
            for pin, before, now in zip(names, previous, levels):
                if before != now:
                    signals[pin].edges.append(t)
        previous, last = levels, t
    if last is None or last <= first:
        raise Invalid("at least two samples required")
    return signals, first, last


def uart(signal, end):
    """Sample each character from its falling start edge, 9600 baud, idle high, 8N1."""
    ready = -math.inf
    for i, t in enumerate(signal.edges):
        if t < ready or (signal.initial ^ (i & 1)) == 0:
            continue
        if t + 9.5 * BIT > end or signal.level(t + BIT / 2) or not signal.level(t + 9.5 * BIT):
            raise Invalid("UART framing or truncated capture")
        value = sum(signal.level(t + (1.5 + n) * BIT) << n for n in range(8))
        yield t, value
        ready = t + 9.5 * BIT


def frames(signal, end):
    wire = bytearray()
    start = finish = None
    for t, octet in uart(signal, end):
        if octet == 0xfd:
            if wire:
                yield start, finish, bytes(wire)
            start, wire = t, bytearray()
        if start is not None:
            if len(wire) >= 512:
                raise Invalid("frame too long")
            wire.append(octet)
            finish = t + 10 * BIT
    if wire:
        yield start, finish, bytes(wire)


def analyze(stream):
    signals, first, end = read_edges(stream)
    messages, errors, skipped = [], Counter(), 0
    for pin, wake in PAIRS:
        try:
            for start, finish, wire in frames(signals[pin], end):
                try:
                    if pin == "PA2" and len(wire) == 2 and wire[1] in (0xcb, 0x22, 0x33, 0xa1):
                        skipped += 1
                        continue
                    message = describe(pin, unpack(wire))
                    if not message:
                        skipped += 1
                        continue
                    if not signals[wake].covers(start, finish):
                        raise Invalid(f"{wake} missing or incomplete")
                    messages.append((start - first, pin, wake, message))
                except Invalid as exc:
                    errors[str(exc)] += 1
        except Invalid as exc:
            errors[str(exc)] += 1
    return sorted(messages), errors, skipped


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("file", type=Path, help="edge CSV from a logic analyzer")
    path = parser.parse_args().file
    if not path.is_file():
        parser.error("provide a regular CSV file")
    try:
        with path.open(encoding="utf-8-sig", newline="") as stream:
            messages, errors, skipped = analyze(stream)
    except (OSError, UnicodeError, csv.Error, Invalid) as exc:
        print(f"Cannot read capture ({exc if isinstance(exc, Invalid) else type(exc).__name__})",
              file=sys.stderr)
        return 2
    for t, pin, wake, message in messages:
        print(f"+{t:.6f}s  {pin}  {wake}  {message}")
    for reason, count in sorted(errors.items()):
        print(f"Rejected: {count} ({reason})", file=sys.stderr)
    print(f"Recognized: {len(messages)}  Skipped: {skipped}  Rejected: {sum(errors.values())}")
    return 0 if messages and not errors else 1


if __name__ == "__main__":
    sys.exit(main())
