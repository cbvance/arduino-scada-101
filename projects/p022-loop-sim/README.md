# Project 22: A Loop-Powered Transmitter Simulator

From *101 Arduino SCADA Projects*, Part III, Analog Inputs.

Reads the loop driven by the LM317 simulator and measures how steady it is.

**Boards:** Uno R3

## Wiring

F3 (+24 V) to loop +. Loop - to TB1-10. ADS1115 as Project 21.

## Console commands

"pv" prints both loops. "st" watches FT_100 for one minute and prints the lowest, the highest, and the difference.

## Notes from the sketch header

Simulator: LM317 IN to loop +. OUT - 56 ohm - 500 ohm trimmer - ADJ. ADJ to loop -. Current = 1.25 V / (56 + trimmer).

## Files

- `config.h`
- `p022-loop-sim.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `analog.h`, `ads1115.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p022-loop-sim
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p022-loop-sim
```
