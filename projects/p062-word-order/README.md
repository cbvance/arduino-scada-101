# Project 62: Floats and Word Order

From *101 Arduino SCADA Projects*, Part VI, Modbus.

A device that serves the same two numbers in every byte order found in the field, so that the orders can be learned against known answers. The numbers are 123.456 (a float) and 100000 (a 32-bit integer).

**Boards:** Nano, Uno R3

## Wiring

The sketch header gives no wiring for this project. See the book.

## Console commands

This sketch adds no console commands.

## Files

- `config.h`
- `p062-word-order.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `mbserver.h`, `mbrtu.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Nano:

```
arduino-cli compile --fqbn arduino:avr:nano projects/p062-word-order
arduino-cli upload -p COM5 --fqbn arduino:avr:nano projects/p062-word-order
```

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p062-word-order
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p062-word-order
```
