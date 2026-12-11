# Project 34: Generate 4-20 mA

From *101 Arduino SCADA Projects*, Part IV, Outputs and Final Elements.

A 4-20 mA output, read back through an input.

**Boards:** Uno R3

## Wiring

MCP4725 VDD 5 V, GND, SDA A4, SCL A5. Its output to the input of the voltage to current module. Module supply from F3. Module current output to TB1-16. For the test, TB1-16 through the meter to TB1-10, which has a 100 ohm shunt read by ADS channel 1.

## Console commands

"ao <percent>", "code <0..4095>", "pv", "i2c".

## Files

- `config.h`
- `p034-ao-current.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `analog.h`, `ads1115.h`, `aout.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p034-ao-current
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p034-ao-current
```
