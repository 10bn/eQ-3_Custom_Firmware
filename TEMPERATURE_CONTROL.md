# Control priorities

The first milestone is a time-limited 0–100% valve request with independent local fallback.
The [development notes](firmware/README.md) give the model's exact thresholds and limitations.
The [controller source](firmware/) is available for offline testing.
These are requirements for a software model. A mechanical test is a separate step.

| Event | Intended response |
|---|---|
| Power loss, reset or expired request | Forget the direct request. Re-evaluate the current room demand. |
| Loss of the external controller | Cancel its active request when loss is known. A finite timeout also covers silent failures. |
| Unreliable actuator or missing local safety measurement | Inhibit motion, report the problem and discard the old request. |
| Frost risk | Take priority over window setback and direct commands when motion is permitted. |
| Open contact | Reduce heating. Closing one of two open windows must not restore heating. |
| External room temperature becomes stale | Return to a valid local reading. Never substitute zero for a missing measurement. |
| Change of local setpoint | Cancel direct control. A future room protocol must also handle duplicates, disconnections and competing changes. |

The thermostat may ask for 70% while still reporting an estimated 40%. The request alone
does not tell us the actual position or water flow. Endpoint calibration, stall detection,
motor timeout and a safe electrical state are required before driving hardware.

## Why test fallback explicitly?

[David's analysis](https://github.com/dbuezas/eq3-custom-fw/blob/192f96585e10f177711dfa5b1ed52d553436bed9/TEMPERATURE_CONTROL.md) describes the original
PI controller, including its sensor correction and slow decay of accumulated error. A room sensor
away from the radiator needs its own calibration. Direct mode must not accumulate hidden demand
and then restore an outdated command after an interruption.

An external sensor and a second thermostat both require a way to receive fresh information.
[The documented radio link](https://github.com/dbuezas/eq3-custom-fw/blob/192f96585e10f177711dfa5b1ed52d553436bed9/HARDWARE.md#radio-to-thermostat-chip)
only forwards recognized commands. The current design does not assume a new BLE command, a
sensor receiver or a room synchronization transport exists on that radio.
