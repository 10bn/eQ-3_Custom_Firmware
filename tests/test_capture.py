"""Synthetic, independent UART waveforms. The tests do not need an analyzer."""
import io
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from tools import capture

BASE = Path(__file__).resolve().parents[1]
# Fixed, precomputed frames. The generator below never calls the decoder's CRC.
REQUEST = bytes.fromhex("FD 23 00 CA 0E")
DISPLAY = bytes.fromhex("FD 01 23 0F 00 03 A0 42 30 00 2E 28 03 70 80 06 E7 C0")
STATUS = bytes.fromhex("FD 02 01 01 2F 04 2A 00 00 00 00 00 00 00 00 00 A4 29")
TELEMETRY = bytes.fromhex("FD 0B 07 00 E7 2A 0B B8 77 01 DA 05")
ESCAPES = bytes.fromhex("FD 0B 07 00 FC 7D 2A 0B FC 7C FC 7F 01 5F 47")
LAST_ESCAPED = bytes.fromhex("FD 0B 07 01 00 2A 0B B8 77 01 B3 FC 7D")
REFERENCE = bytes.fromhex("FD 91 7E 67")


def waveform(*traffic, baud=9600, header="time_s,PA2,PA3,PE7,PE6", wake=True,
             early=False, bad_stop=False, swap=False, extra_delay=0):
    levels = [1, 1, 0, 0]
    samples = [header, "0.000000,1,1,0,0"]
    t = 0.001

    def change(channel, state):
        if levels[channel] != state:
            levels[channel] = state
            samples.append(f"{t:.6f}," + ",".join(map(str, levels)))

    for index, data in traffic:
        line = 2 + (1 - index if swap else index)
        if wake:
            change(line, 1)
        t += 0.005 if index == 1 else 0.025
        for char in data:
            bits = [0] + [(char >> n) & 1 for n in range(8)] + [0 if bad_stop else 1]
            for bit in bits:
                change(index, bit)
                t += 1 / baud
            if early:
                t += 1e-5
                change(line, 0)
                t += 1e-5
            t += extra_delay
        t += 0.0001
        change(line, 0)
        t += 0.002
    samples.append(f"{t:.6f}," + ",".join(map(str, levels)))
    return "\n".join(samples) + "\n"


def decode(*traffic, **options):
    return capture.analyze(io.StringIO(waveform(*traffic, **options)))


class CaptureTest(unittest.TestCase):
    def test_fixed_vector(self):
        self.assertEqual(capture.unpack(REFERENCE), b"\x91")
        self.assertEqual(capture.crc16(b"123456789"), 0xaee7)

    def test_escaped(self):
        self.assertEqual(capture.unpack(ESCAPES), bytes.fromhex("0B 07 00 FD 2A 0B FC FF 01"))
        self.assertIn("25.6 C", decode((0, LAST_ESCAPED))[0][0][3])

    def test_order_and_direction(self):
        rows, errors, skipped = decode((1, REQUEST), (0, DISPLAY), (0, STATUS), (0, TELEMETRY))
        self.assertEqual((errors, skipped), ({}, 0))
        self.assertEqual([x[1] for x in rows], ["PA3", "PA2", "PA2", "PA2"])
        self.assertAlmostEqual(rows[0][0], 0.006)
        self.assertEqual(rows[0][2], "PE6")
        self.assertIn("13 bytes", rows[1][3])
        self.assertIn("reported=47%", rows[2][3])
        self.assertIn("sensor=23.1 C", rows[3][3])
        self.assertIn("119/255", rows[3][3])

    def test_timing_and_csv(self):
        header = "Time [s], Channel 0, Channel 1, Channel 2, Channel 3"
        for baud in (9500, 9600, 9700):
            rows, errors, _ = decode((0, TELEMETRY), header=header, baud=baud, extra_delay=0.00003)
            self.assertEqual((len(rows), errors), (1, {}))

    def test_no_wake(self):
        for option in ({"wake": False}, {"early": True}, {"swap": True}):
            rows, errors, _ = decode((0, STATUS), **option)
            self.assertFalse(rows)
            self.assertIn("PE7 missing or incomplete", errors)

    def test_crc_and_framing(self):
        for frame in (STATUS[:-1], STATUS[:-1] + b"\x00", TELEMETRY[:-3] + b"\xfc"):
            self.assertTrue(decode((0, frame))[1])
        self.assertTrue(decode((0, STATUS), bad_stop=True)[1])
        for frame in ("91 7E 67", "FD FC FD", "FD FC 91", "FD FC", "FD 00"):
            with self.assertRaises(capture.Invalid):
                capture.unpack(bytes.fromhex(frame))

    def test_only_allowed_messages(self):
        rows, errors, skipped = decode((0, REFERENCE), (0, b"\xfd\xa1"), (1, TELEMETRY))
        self.assertEqual((rows, errors, skipped), ([], {}, 3))
        for payload in ("02 01 01", "0B 07 00", "01 23", "0C 04 00 00 00"):
            with self.assertRaises(capture.Invalid):
                capture.describe("PA2", bytes.fromhex(payload))

    def test_bad_csv(self):
        prefix = "time_s,PA2,PA3,PE7,PE6\n0,1,1,0,0\n"
        for data in ("", "time_s,x,y,z,b\n", prefix, prefix + "0,1,1,0,0",
                     prefix + "nan,1,1,0,0", prefix + "1,2,1,0,0", prefix + "2,0"):
            with self.assertRaises(capture.Invalid):
                capture.analyze(io.StringIO(data))

    def test_cli_and_redaction(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "edges.csv"
            for data, code in ((waveform((0, STATUS)), 0), (waveform((0, REFERENCE)), 1),
                               ("invalid", 2), (waveform((0, STATUS[:-1])), 1)):
                path.write_text(data, encoding="utf-8-sig")
                run = subprocess.run([sys.executable, str(BASE / "tools/capture.py"), str(path)],
                                     text=True, capture_output=True, timeout=5)
                self.assertEqual(run.returncode, code, run.stderr)
                self.assertNotIn("7E 67", run.stdout + run.stderr)
                if code == 0:
                    self.assertIn("reported=47%", run.stdout)


if __name__ == "__main__":
    unittest.main()
