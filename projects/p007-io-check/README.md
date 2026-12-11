# Project 7: Build the Bench Panel and Its I/O List

From *101 Arduino SCADA Projects*, Part I, The Bench.

Reports every discrete input change by tag and terminal number. A point to point checkout tool.

**Boards:** Uno R3

## Wiring

The sketch header gives no wiring for this project. See the book.

## Console commands

This sketch adds no console commands.

## Files

- `config.h`
- `io.h`
- `p007-io-check.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p007-io-check
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p007-io-check
```
