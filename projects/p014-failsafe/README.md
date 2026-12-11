# Project 14: Float Switches and Fail-Safe Wiring

From *101 Arduino SCADA Projects*, Part II, Discrete Inputs.

The same alarm wired two ways, to show which one survives a broken wire.

**Boards:** Uno R3

## Wiring

The sketch header gives no wiring for this project. See the book.

## Console commands

This sketch adds no console commands.

## Files

- `config.h`
- `p014-failsafe.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p014-failsafe
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p014-failsafe
```
