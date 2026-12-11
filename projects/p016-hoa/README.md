# Project 16: Selector Switch: Hand, Off, Auto

From *101 Arduino SCADA Projects*, Part II, Discrete Inputs.

Decodes a three position selector from two contacts and reports the combination the switch cannot make as a fault.

**Boards:** Uno R3

## Wiring

HAND contact TB1-5 (D6), AUTO contact TB1-6 (D7), both to 0 V on TB1-7. Internal pull-ups.

## Console commands

This sketch adds no console commands.

## Files

- `config.h`
- `p016-hoa.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p016-hoa
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p016-hoa
```
