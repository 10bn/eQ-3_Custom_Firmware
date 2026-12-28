# CC-RT-BLE hardware

[Start with the intact spare](docs/first-check.md) · [UART capture](PROTOCOL.md) · [Control logic](TEMPERATURE_CONTROL.md)

The first target is the **CC-RT-BLE-EQ**. Check the label. Other eQ-3 models can look
similar and route the motor to different pins.

| Component | Role | What we can test today |
|---|---|---|
| IC1 · STM8L052C6, LQFP48 | Thermostat logic, display, keys, temperature, actuator | Control decisions in a simulator |
| BTM1 · BCM20736 | Bluetooth and the serial link to IC1 | Decode synthetic serial traffic offline |
| Mechanical drive | Motor, gearbox and plunger | Record the original startup behaviour on a spare |

## Before working on a board

Removing read protection erases the STM8, including the original bootloader and
device data. That also removes the existing Bluetooth update path for this chip.
A read through a debugger can halt the CPU. Leave programming headers disconnected.
See [David's warning](https://github.com/dbuezas/eq3-custom-fw/blob/192f96585e10f177711dfa5b1ed52d553436bed9/HARDWARE.md#before-you-erase-anything).

**There is no motor driver in this project.** PD4 to PD7 appear to drive an H-bridge.
An incorrect combination can short the batteries. The switching sequence and polarity
were inferred upstream and remain unverified here. Neither a reset nor high-impedance
outputs should be assumed safe. A later electrical test requires a separate bench,
current limiting, a verified off state and an independent cutoff.

## Signal map

![STM8L052C6 package viewed from above, with pin functions and uncertain bridge connections](docs/stm8-pinout.svg)

Pin numbers refer to the chip in top view. The placement of a header or test pad
cannot be inferred from this drawing.

| Function | STM8 pins | Evidence and limits |
|---|---|---|
| UART | 3 PA2 TX, 4 PA3 RX | Relative to IC1. The programming UART at PRG2 is separate. |
| Wake | 48 PE7 out, 47 PE6 in | Active high according to upstream. |
| Local NTC | 46 PC7 divider supply, 42 PC3 ADC input 5 | Higher sample values mean a colder sensor. Calibration at room temperature cannot establish a frost threshold. |
| Rotation and keys | 37/38 PC0/1, 41 PC2, 43 PC4, 1 PA0 | PA0 shares its function with SWIM. |
| LCD | 4 commons, 18 segment outputs | 72 visible elements. PB4/PB5 also have reported factory-test roles. |
| Motor feedback | 32 PF0 ADC input 24 | No separate position encoder is documented. Detecting a stall and estimating travel are separate tasks. |

A requested percentage, an estimated position and actual water flow are three different values.
An estimate can drift without a reference point, as discussed in [issue 18](https://github.com/dbuezas/eq3-custom-fw/issues/18#issuecomment-7568974200).

## Sources and confidence

The package numbers follow [ST, STM8L052C6, figure 3 and table 4](https://www.st.com/resource/en/datasheet/stm8l052c6.pdf#page=23).
The board functions come from [David Buezas's notes](https://github.com/dbuezas/eq3-custom-fw/blob/192f96585e10f177711dfa5b1ed52d553436bed9/HARDWARE.md).
The [display table](https://github.com/dbuezas/eq3-custom-fw/blob/192f96585e10f177711dfa5b1ed52d553436bed9/HARDWARE.md#display) is particularly useful for checking LCD results.
These are references for an independent implementation. We have not verified the nets
on our spare. The [manufacturer's instructions](https://www.eq-3.com/downloads/download/eqiva/bda/CC-RT-BLE-EQ_UM_GE_eQ-3_211207.pdf#page=1) cover normal use.
