# Project 4: The Scan Loop That Never Blocks

From *101 Arduino SCADA Projects*, Part I, The Bench.

A task scheduler on millis() and a scan time monitor.

**Boards:** Uno R3

## Wiring

The sketch header gives no wiring for this project. See the book.

## Console commands

This sketch adds no console commands.

## Files

- `p004-scan.ino`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p004-scan
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p004-scan
```
