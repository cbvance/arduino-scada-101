# Project 15: Read a Quadrature Encoder

From *101 Arduino SCADA Projects*, Part II, Discrete Inputs.

Decodes a quadrature encoder with a state table.

**Boards:** Uno R3

## Wiring

encoder A to D6, B to D7, common to 0 V. Internal pull-ups. Polled every scan. Good for a hand-turned encoder. A motor shaft needs interrupts or a counter chip.

## Console commands

"pos" prints position and errors, "zero" clears both.

## Files

- `config.h`
- `p015-encoder.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p015-encoder
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p015-encoder
```
