# Project 20: Read a 4-20 mA Loop Across a Shunt

From *101 Arduino SCADA Projects*, Part III, Analog Inputs.

A 4-20 mA loop read as the voltage across a shunt.

**Boards:** Uno R3

## Wiring

F3 (+24 V) - generator - TB1-9. Shunt 250 ohm, 0.1 percent, from TB1-9 to TB1-7 (0 V). TB1-9 - 10k - A1. 0.1 uF A1 to GND.

## Console commands

"pv" prints milliamps, percent of span, and feet. The reference is the 5 V rail, taken as exactly LOGIC_MV. It is not, which is why the limits in FAT-020 are wide. See Project 21.

## Files

- `config.h`
- `p020-loop-shunt.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `analog.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p020-loop-shunt
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p020-loop-shunt
```
