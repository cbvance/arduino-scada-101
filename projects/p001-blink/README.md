# Project 1: Install the Toolchain and Prove It

From *101 Arduino SCADA Projects*, Part I, The Bench.

Proves the toolchain end to end.

**Boards:** Uno R3

## Wiring

The sketch header gives no wiring for this project. See the book.

## Console commands

This sketch adds no console commands.

## Files

- `p001-blink.ino`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p001-blink
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p001-blink
```
