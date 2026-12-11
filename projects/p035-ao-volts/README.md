# Project 35: Generate 0 to 10 Volts

From *101 Arduino SCADA Projects*, Part IV, Outputs and Final Elements.

A 0 to 10 V output from the MCP4725 and an LM358.

**Boards:** Uno R3

## Wiring

MCP4725 output to LM358 pin 3. Pin 8 to +24 V (F3), pin 4 to GND. 10k from pin 1 to pin 2, 10k from pin 2 to GND: gain 2. Pin 1 to TB1-16.

## Console commands

"ao <percent>", "pv", "i2c".

## Files

- `config.h`
- `p035-ao-volts.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `aout.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p035-ao-volts
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p035-ao-volts
```
