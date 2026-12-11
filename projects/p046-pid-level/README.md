# Project 46: PID Level Control

From *101 Arduino SCADA Projects*, Part V, Control Logic.

A PI controller holds the wet well level by setting pump speed. Tested open loop against the signal generator, then closed loop against a simulated well.

**Boards:** Uno R3

## Wiring

Bench: Part V wiring, plus the 0 to 10 V output of Project 35 on TB1-16 (MCP4725 and LM358). 0 to 100 percent speed is 0 to 10 V.

## Console commands

"sp <ft>", "auto", "man", "man <percent>", "pv", "sim <0|1>", "qin <gpm>".

## Files

- `config.h`
- `p046-pid-level.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`, `outputs.h`, `analog.h`, `ads1115.h`, `loop420.h`, `logic.h`, `station.h`, `aout.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p046-pid-level
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p046-pid-level
```
