# Project 10: Debounce a Contact

From *101 Arduino SCADA Projects*, Part II, Discrete Inputs.

Counts every raw edge and every debounced change, so the two can be compared.

**Boards:** Uno R3

## Wiring

switch between TB1-1 (D2) and TB1-7 (0 V). Internal pull-up.

## Console commands

"cnt" prints both counts, "clr" zeroes them. Self-contained so it reads the same as the book. From Project 11 on, debounce comes from inputs.h.

## Files

- `config.h`
- `p010-debounce.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p010-debounce
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p010-debounce
```
