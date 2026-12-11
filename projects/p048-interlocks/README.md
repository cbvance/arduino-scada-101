# Project 48: Permissives and Interlocks

From *101 Arduino SCADA Projects*, Part V, Control Logic.

Permissives decide whether a pump may start, interlocks stop it while it runs, and the controller can say which.

**Boards:** Uno R3

## Wiring

Bench: Part V wiring.

## Console commands

"start", "stop", "rst", "st", "why".

## Files

- `config.h`
- `p048-interlocks.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`, `outputs.h`, `analog.h`, `ads1115.h`, `loop420.h`, `logic.h`, `station.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p048-interlocks
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p048-interlocks
```
