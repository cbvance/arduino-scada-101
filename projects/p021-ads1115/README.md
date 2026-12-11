# Project 21: A Precision Reference and the ADS1115

From *101 Arduino SCADA Projects*, Part III, Analog Inputs.

Both loops through the ADS1115, and a 4.096 V reference read by the ADS1115 and by the Uno for comparison.

**Boards:** Uno R3

## Wiring

ADS1115 VDD 5 V, GND, SDA A4, SCL A5, ADDR GND. TB1-9  (LT_100): 100 ohm shunt to TB1-7, 10k to ADS channel 0. TB1-10 (FT_100): 100 ohm shunt to TB1-7, 10k to ADS channel 1. LM4040 4.096 V output to ADS channel 3 and to Uno pin A2.

## Console commands

"pv" prints both loops, "ref" prints the reference both ways.

## Files

- `config.h`
- `p021-ads1115.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `analog.h`, `ads1115.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p021-ads1115
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p021-ads1115
```
