# Project 24: Thermocouple Temperature with the MAX31855

From *101 Arduino SCADA Projects*, Part III, Analog Inputs.

A type K thermocouple through a MAX31855.

**Boards:** Uno R3

## Wiring

module VIN 5 V, GND, CLK D13, DO D12, CS D10. Type K: yellow is positive, red is negative. Uses only SPI, which comes with every Arduino core. No library. D13 is the SPI clock here, so this sketch has no heartbeat LED.

## Console commands

"pv" prints the tip and the cold junction in degrees F.

## Files

- `config.h`
- `p024-thermocouple.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `analog.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p024-thermocouple
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p024-thermocouple
```
