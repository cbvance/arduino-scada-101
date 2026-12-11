# Project 25: Read a Pressure Transducer

From *101 Arduino SCADA Projects*, Part III, Analog Inputs.

A ratiometric pressure transducer, read as a percent of its own supply.

**Boards:** Uno R3

## Wiring

transducer red to 5 V, black to TB1-7 (0 V), signal to TB1-10. TB1-10 to A2. 100k from TB1-10 to TB1-7 pulls an open input low. Output is 10 percent of supply at 0 psi and 90 percent at 100 psi.

## Console commands

"pv" prints percent of supply, psi, feet of water, quality.

## Files

- `config.h`
- `p025-pressure.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `analog.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p025-pressure
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p025-pressure
```
