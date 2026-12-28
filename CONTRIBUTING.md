# Working on the CC-RT-BLE

## Branches

- **main** is the shared project baseline. Target it for documentation and independent tool changes.
- **next** is for new firmware work, its tests and tools that depend on unreleased changes.
- A change that affects both should target `next` first. Publish a firmware release only after
  the target board, bench results and limitations have been documented. Keep released versions immutable.

This split follows [David's workflow](https://github.com/dbuezas/eq3-custom-fw/blob/192f96585e10f177711dfa5b1ed52d553436bed9/CONTRIBUTING.md).
There is no automatic flash, release, upload or deployment step.

## Local checks

With Make, a C99 compiler, Python 3.9 or later and Node.js 20 or later, run from the repository root

```sh
make test
```

This runs the recording, worksheet, controller and host stress tests.
None of the tests communicates with hardware.

## Reporting results

Describe the model, software version if known, power state, procedure and observable result.
Distinguish measurements on a real device from simulator results and inferred pin functions.
Use synthetic test cases. Keep device identifiers, private recordings, serial numbers, pairing
information and firmware extracts out of issues and commits.

Please contribute only work you can share under the [MIT License](LICENSE.md).
Reference other projects by link and state what you measured independently.

## Controller checks

`make demo` needs Make and a C99 compiler. `make test` also needs Python and Node.js as
described above. `make test-sanitize` exercises both native programs with AddressSanitizer
and UndefinedBehaviorSanitizer on a supporting compiler. The stress sequence uses a fixed seed.

`make test-stm8` was verified with SDCC 4.6.0 and the accompanying `ucsim_stm8`.
Put both executables on PATH, or use explicit paths in `SDCC` and `SIM`. A project-local
installation at `local/toolchain/sdcc/<version>/bin/` is also detected.
The build produces a simulator-only test executable under `build/stm8/`.
It contains no startup sequence for this board. Never program it onto hardware.

The test runner sets SP to 0x07FF for the [2 KiB SRAM on this target](https://www.st.com/resource/en/datasheet/stm8l052c6.pdf#page=30)
and reserves the top 512 bytes as a test stack. It checks the link map, the stop address,
the marker and failure line in simulated RAM, the number of checks against the native run,
and the observed stack low-water mark. This tests instruction execution, not electrical or
peripheral behaviour. An unexpected simulator exit is a failure.
