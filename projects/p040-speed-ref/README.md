# Project 40: Send a Speed Reference to a Drive

From *101 Arduino SCADA Projects*, Part IV, Outputs and Final Elements.

A run contact and a 0 to 10 V speed reference for a variable speed drive. Clamped to a minimum speed and ramped.

**Boards:** Uno R3

## Wiring

relay module IN1 D8, channel 1 COM and NO as a dry run contact. MCP4725 and LM358 as Project 35: 0 to 10 V on TB1-16.

## Console commands

"spd <Hz>", "run <0|1>", "pv".

## Files

- `config.h`
- `p040-speed-ref.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `outputs.h`, `aout.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p040-speed-ref
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p040-speed-ref
```
