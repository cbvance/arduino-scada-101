# Project 6: Cross Between 5 Volt and 3.3 Volt Logic

From *101 Arduino SCADA Projects*, Part I, The Bench.

Measures a resistor divider and a MOSFET level shifter before any 3.3 V part is connected.

**Boards:** Uno R3

## Wiring

D8 - R1 1k - A0 - R2 2k - GND. D9 - shifter HV1, shifter LV1 - A1, HV = 5V, LV = 3.3V.

## Console commands

This sketch adds no console commands.

## Files

- `config.h`
- `p006-levels.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p006-levels
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p006-levels
```
