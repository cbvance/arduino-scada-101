# Project 33: Switch with a Solid State Relay

From *101 Arduino SCADA Projects*, Part IV, Outputs and Final Elements.

A DC solid state relay, and fifty operations in ten seconds.

**Boards:** Uno R3

## Wiring

SSR control + to D10, control - to GND. SSR load + to the output power terminal, load - to the pilot light, light to TB1-7.

## Console commands

"out XA_100 <0|1>", "outs", "cyc" runs 50 on-off cycles.

## Files

- `config.h`
- `p033-ssr.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `outputs.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p033-ssr
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p033-ssr
```
