# Project 32: Switch a DC Load with a MOSFET

From *101 Arduino SCADA Projects*, Part IV, Outputs and Final Elements.

A low-side MOSFET switch with pulse width modulation.

**Boards:** Uno R3

## Wiring

D9 - 220 ohm - gate. 10k gate to source. Source to 0 V. Drain to LOAD-. LOAD+ to the output power terminal. 1N4007 from LOAD- to LOAD+, band at LOAD+.

## Console commands

"pwm <0..100>" sets the duty in percent.

## Files

- `config.h`
- `p032-mosfet.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p032-mosfet
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p032-mosfet
```
