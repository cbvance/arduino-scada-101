# Project 3: A Diagnostic Console on the Serial Port

From *101 Arduino SCADA Projects*, Part I, The Bench.

A command line on the USB serial port.

**Boards:** Uno R3

## Wiring

Pin roles: D0-D1 serial, D2-D7 inputs, D8-D13 outputs.

## Console commands

This sketch adds no console commands.

## Notes from the sketch header

Serial monitor: 115200 baud, line ending Newline.

## Files

- `p003-console.ino`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p003-console
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p003-console
```
