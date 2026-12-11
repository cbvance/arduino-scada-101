# Project 30: A Two Point Field Calibration

From *101 Arduino SCADA Projects*, Part III, Analog Inputs.

A two point calibration of the LT_100 loop, stored in EEPROM.

**Boards:** Uno R3

## Wiring

as Project 29. The meter in series is the standard. corrected mA = uncorrected mA x gain + offset

## Console commands

"pv" prints corrected milliamps, feet, and quality. "cal"     prints gain and offset. "cal lo"  with 4.000 mA applied. "cal hi"  with 20.000 mA applied. Solves and stores. "cal clr" returns to gain 1, offset 0.

## Files

- `config.h`
- `p030-calibrate.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `analog.h`, `ads1115.h`, `filters.h`, `loop420.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p030-calibrate
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p030-calibrate
```
