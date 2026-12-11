# Project 18: An Eight Point Input Module with a Shift Register

From *101 Arduino SCADA Projects*, Part II, Discrete Inputs.

Eight contacts read through a 74HC165 on three pins.

**Boards:** Uno R3

## Wiring

74HC165 pin 1 (PL) - D12, pin 2 (CP) - D11, pin 9 (Q7) - D7, pin 15 (CE) and pin 10 (DS) - GND, pin 16 - 5V, pin 8 - GND, 0.1 uF across pins 16 and 8. Inputs D0..D7 on pins 11,12,13,14,3,4,5,6, each with 10k to 5 V and a contact to 0 V.

## Console commands

"di8" prints the image.

## Files

- `config.h`
- `p018-shift-in.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p018-shift-in
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p018-shift-in
```
