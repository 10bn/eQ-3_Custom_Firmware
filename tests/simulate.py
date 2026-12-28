#!/usr/bin/env python3
"""Check the same assertions on an SDCC/STM8 image, entirely inside uCsim."""
from pathlib import Path
import re
import subprocess
import sys
import tempfile


def require(ok, message):
    if not ok:
        raise RuntimeError(message)


def symbol(mapping, name):
    match = re.search(r"^\s*([0-9a-f]+)\s+_" + name + r"\b", mapping, re.M | re.I)
    require(match, "Missing test symbol " + name)
    return int(match[1], 16)


def verify(output, stop, report, expected):
    reached = re.search(r"Stop at 0x([0-9a-f]+):\s+\(104\) Breakpoint", output, re.I)
    require(reached and int(reached[1], 16) == stop, "Did not reach test completion")
    require("Limit= 0x05ff" in output and "Stack overflow" not in output,
            "The 512-byte test stack guard was not active or was exceeded")
    data = re.search(rf"^0x0*{report:x}\s+((?:[0-9a-f]{{2}}\s+){{5}})", output, re.M | re.I)
    require(data, "Report not found")
    fields = bytes.fromhex(data[1])
    require(fields[0] == 0xa5, "Completion marker missing")
    line = int.from_bytes(fields[1:3], "big")
    count = int.from_bytes(fields[3:5], "big")
    require(not line, f"STM8 assertion failed at tests/test_control.c line {line}")
    require(count > 0 and count == expected, f"STM8 ran {count} checks, host ran {expected}")
    low = re.search(r"Most value of stack pointer=\s*0x([0-9a-f]+)", output, re.I)
    require(low and 0x600 <= int(low[1], 16) <= 0x7ff, "Stack left the test region")
    print(f"STM8L052C simulation passed: {count} checks, lowest SP 0x{int(low[1], 16):04x}")


def main(simulator, native, image):
    binary = Path(image)
    mapping = binary.with_suffix(".map").read_text()
    report = symbol(mapping, "test_report")
    stop = symbol(mapping, "test_finished")
    require(report + 5 <= 0x600 and 0x8000 <= stop <= 0xffff, "Test addresses outside target")
    for section, start, size in re.findall(
            r"^(\w+)\s+([0-9a-f]{8})\s+([0-9a-f]{8})\s+=", mapping, re.M | re.I):
        start, size = int(start, 16), int(size, 16)
        require(start + size <= 0x600 or (start >= 0x8000 and start + size <= 0x10000),
                f"{section} outside RAM/flash budget")
    host = subprocess.run([native], check=True, capture_output=True, text=True, timeout=10)
    expected = int(re.fullmatch(r"Control checks passed: (\d+)\s*", host.stdout)[1])

    # The L052C model in uCsim 4.6 can start SP at 0x17ff. The real part has 2 KiB.
    commands = (
        "expression /x cpu_0_cfg[0]=0x05ff\n"
        "expression /x SP=0x07ff\n"
        f"break 0x{stop:x}\n"
        "step 5000000\n"
        f"dump /h rom 0x{report:x} 0x{report + 4:x}\n"
        "state\nquit\n"
    )
    with tempfile.TemporaryFile(mode="w+") as stream:
        stream.write(commands)
        stream.seek(0)
        run = subprocess.run([simulator, "-q", "-t", "STM8L052C", "-c", "-", str(binary)],
                             stdin=stream, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                             timeout=20, text=True, check=True)
    try:
        verify(run.stdout, stop, report, expected)
    except RuntimeError:
        print(run.stdout[-1500:], file=sys.stderr)
        raise


if __name__ == "__main__":
    main(*sys.argv[1:])
