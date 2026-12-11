# Project 49: First-Out Trip Capture

From *101 Arduino SCADA Projects*, Part V, Control Logic.

When several things go wrong together, record which went wrong first.

**Boards:** Uno R3

## Wiring

Bench: Part V wiring.

## Console commands

"start", "stop", "rst", "st", "fo".

## Files

- `config.h`
- `p049-first-out.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`, `outputs.h`, `analog.h`, `ads1115.h`, `loop420.h`, `logic.h`, `station.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p049-first-out
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p049-first-out
```
