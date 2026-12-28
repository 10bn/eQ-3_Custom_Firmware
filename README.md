# eQ-3 Custom Firmware

**Early development · No installable firmware.** Leave the original bootloader in place.
Removing read protection erases it. The motor bridge has not been verified on our hardware.

Independent firmware project for the **eQ-3 / Eqiva CC-RT-BLE** radiator thermostat.
The goal is to let thermostats in the same room coordinate over Bluetooth Low Energy (BLE)
and keep heating safely without Home Assistant, a gateway or a cloud service.

## Project goals

1. **Direct valve control.** Set the valve opening from 0 to 100% and read back its estimated position.
   If a command expires or the controller stops responding, the thermostat resumes local temperature control.
2. **External room sensor.** Receive temperature readings directly from a BLE sensor.
   If readings become stale, switch back to the built-in sensor.
3. **Room synchronization.** Let thermostats in the same room coordinate heating directly over BLE.
   Changing the setpoint or mode on one thermostat updates the whole group.
4. **Window contacts.** Receive open and closed events directly from BLE contacts.
   Reduce heating while a window is open, keep frost protection active and resume normal control once all windows close.

## Try it without flashing

| What you have | Where to start |
|---|---|
| An intact spare | [First check / Erster Gerätecheck](docs/first-check.md). Open the downloaded [offline worksheet](webapp/index.html) locally. Stop at steady `InS`. |
| A computer | [Run the control tests](#development-tests) and compare [control priorities](TEMPERATURE_CONTROL.md). |
| A recorded logic trace | [Analyze the four UART and wake signals](PROTOCOL.md) with Python. |

Direct valve control with automatic fallback is the first milestone. The control code
runs in simulation. On-device motor actuation,
radio reception of sensor broadcasts and communication between thermostats remain unverified.

<details>
<summary>Projektziele auf Deutsch</summary>

Die Heizkörper eines Raums sollen über Bluetooth Low Energy (BLE) gemeinsam regeln und
auch ohne Home Assistant, Gateway oder Cloud zuverlässig weiterheizen.

1. **Ventil direkt steuern.** Öffnung von 0 bis 100 % vorgeben und die geschätzte Position auslesen.
   Läuft die Vorgabe ab oder fällt die externe Steuerung aus, übernimmt die lokale Temperaturregelung.
2. **Externen Raumfühler nutzen.** Die Raumtemperatur direkt per BLE empfangen.
   Bei veralteten Messwerten übernimmt der eingebaute Fühler.
3. **Heizkörper im Raum synchronisieren.** Die Thermostate stimmen den Heizbetrieb direkt per BLE ab.
   Änderungen an Sollwert oder Betriebsart eines Geräts gelten für die gesamte Raumgruppe.
4. **Fensterkontakte einbinden.** BLE-Kontakte direkt auswerten, bei offenem Fenster die Heizleistung
   absenken und nach dem Schließen aller Fenster wieder normal regeln. Der Frostschutz bleibt aktiv.

</details>

## Development tests

The portable C controller runs without a thermostat. From the project root

```sh
make demo         # two simulated radiators with different initial temperatures
make test         # host controller, stress test, capture reader and offline checklist
make test-stm8    # same C checks in uCsim, needs SDCC and ucsim_stm8
```

In the demo the first thermostat requests 70% for 60 seconds. Its estimated position
stays at 40% until another measurement arrives. The two heads share a setpoint,
react to a window contact and fall back to their own sensors when room data expires.
All readings are synthetic.

See the [controller interfaces and test parameters](firmware/README.md).
The simulator program is a test harness. **Do not flash it.**

## Hardware reference

See the [board notes](HARDWARE.md) and [48-pin diagram](docs/stm8-pinout.svg).
The initial design targets the STM8L052C6 thermostat controller.
Thanks to [David Buezas](https://github.com/dbuezas) for documenting the
[board and its link to the BCM20736 radio](https://github.com/dbuezas/eq3-custom-fw/blob/192f96585e10f177711dfa5b1ed52d553436bed9/HARDWARE.md).

## License and development

The original code and documentation are available under the [MIT License](LICENSE.md).
Commercial use, modification and redistribution are permitted. Include the copyright
and license notices with copies or substantial portions of the software.

This repository contains no third-party firmware or bootloader. Linked projects
retain their own terms.

[Contributing and running tests](CONTRIBUTING.md) · [Changelog](CHANGELOG.md)
