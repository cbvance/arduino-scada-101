# Project 12: Inductive Proximity Sensors, NPN and PNP

From *101 Arduino SCADA Projects*, Part II, Discrete Inputs.

One PNP and one NPN proximity sensor, each through its own Project 11 input circuit.

**Boards:** Uno R3

## Wiring

PNP: black wire to IN+ of channel 1 (TB1-5), IN- to 0 V.

NPN: +24 V to IN+ of channel 2, black wire to IN- (TB1-6). Both channels pull their pin LOW when the sensor sees metal.

## Console commands

This sketch adds no console commands.

## Files

- `config.h`
- `p012-prox.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p012-prox
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p012-prox
```
