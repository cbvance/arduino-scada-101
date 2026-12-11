# Project 36: Fire a Solenoid Valve

From *101 Arduino SCADA Projects*, Part IV, Outputs and Final Elements.

A 24 VDC solenoid valve on the MOSFET switch board.

**Boards:** Uno R3

## Wiring

switch board channel 1, gate on D9 (Project 32). Valve coil between LOAD+ and LOAD-. The 1N4007 across the load terminals, band at LOAD+, must be fitted. XV_101 is normally closed: energize to open. Safe state is closed.

## Console commands

"out XV_101 <0|1>", "outs".

## Files

- `config.h`
- `p036-solenoid.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `outputs.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p036-solenoid
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p036-solenoid
```
