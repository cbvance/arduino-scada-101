# Project 23: RTD Temperature with the MAX31865

From *101 Arduino SCADA Projects*, Part III, Analog Inputs.

A three-wire PT100 through a MAX31865.

**Boards:** Uno R3

## Wiring

module VIN 5 V, GND, CLK D13, SDO D12, SDI D11, CS D10. Module jumpers set for three wires. Probe: the two like-colored leads to F+ and RTD+, the odd lead to RTD-. Uses only SPI, which comes with every Arduino core. No library. D13 is the SPI clock here, so this sketch has no heartbeat LED.

## Console commands

"pv" prints ohms, degrees F, and quality.

## Files

- `config.h`
- `p023-rtd.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `analog.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p023-rtd
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p023-rtd
```
