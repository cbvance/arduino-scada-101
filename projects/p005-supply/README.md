# Project 5: 24 Volt Bench Power, Fused and Monitored

From *101 Arduino SCADA Projects*, Part I, The Bench.

The controller measures its own 24 V supply.

**Boards:** Uno R3

## Wiring

+24 V bus - R1 47k - A0 - R2 10k - 0 V common.

## Console commands

This sketch adds no console commands.

## Files

- `config.h`
- `p005-supply.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p005-supply
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p005-supply
```
