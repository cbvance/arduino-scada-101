# Project 31: Drive a Relay

From *101 Arduino SCADA Projects*, Part IV, Outputs and Final Elements.

Three relay outputs from a point table.

**Boards:** Uno R3

## Wiring

relay module VCC 5 V, GND, IN1 D8, IN2 D9, IN3 D10. The module is active low. COM on each channel to the output power terminal. NO to TB1-13, TB1-14, TB1-15.

## Console commands

"out <tag> <0|1>", "outs".

## Files

- `config.h`
- `p031-relay.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `outputs.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p031-relay
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p031-relay
```
