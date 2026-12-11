# Project 29: Detect a Broken Wire and Flag Bad Quality

From *101 Arduino SCADA Projects*, Part III, Analog Inputs.

Every analog value carries a quality, and a bad value is held, not shown.

**Boards:** Uno R3

## Wiring

as Project 21. Generator on the LT_100 loop at TB1-9.

## Console commands

"pv" prints milliamps, feet, and quality as word and code.

## Files

- `config.h`
- `p029-quality.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `analog.h`, `ads1115.h`, `loop420.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p029-quality
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p029-quality
```
