# Project 19: Read 0 to 5 Volts and Scale to Engineering Units

From *101 Arduino SCADA Projects*, Part III, Analog Inputs.

Read a voltage, scale it to feet from a point table.

**Boards:** Uno R3

## Wiring

potentiometer ends to 5 V and TB1-7 (0 V), wiper to TB1-9. TB1-9 is wired to A1.

## Console commands

"pv" prints raw count, volts, and the scaled value.

## Files

- `config.h`
- `p019-scale.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `analog.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p019-scale
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p019-scale
```
