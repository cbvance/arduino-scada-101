# Project 44: On-Delay and Off-Delay Timers

From *101 Arduino SCADA Projects*, Part V, Control Logic.

An on-delay, an off-delay, and a restart lockout.

**Boards:** Uno R3

## Wiring

Bench: Part V wiring. The LSL_100 switch on TB1-4 is the test input: open it and, three seconds later, the alarm output comes on. "run 1" turns on P101_START and P102_START together. "run 0" drops P101_START at once and P102_START five seconds later, standing in for a seal water valve that stays open after the pump stops. A stopped pump cannot be restarted for ten seconds.

## Console commands

"run <0|1>", "t".

## Files

- `config.h`
- `p044-timers.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`, `outputs.h`, `analog.h`, `ads1115.h`, `loop420.h`, `logic.h`, `station.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p044-timers
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p044-timers
```
