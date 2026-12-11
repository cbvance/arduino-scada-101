# Project 53: Hand, Off, Auto Mode Handling

From *101 Arduino SCADA Projects*, Part V, Control Logic.

What the controller does with a pump in each position of its selector, and with the pump beside it.

**Boards:** Uno R3

## Wiring

Bench: Part V wiring. The selector HS_100 belongs to P101. P102 has no selector on this bench and is always in AUTO. On a real starter the HAND contact runs the motor through its own wiring. Here the selector has two contact blocks and both are inputs, so the controller runs P101 in HAND.

## Console commands

"st", "rst".

## Files

- `config.h`
- `p053-hoa-modes.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`, `outputs.h`, `analog.h`, `ads1115.h`, `loop420.h`, `logic.h`, `station.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p053-hoa-modes
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p053-hoa-modes
```
