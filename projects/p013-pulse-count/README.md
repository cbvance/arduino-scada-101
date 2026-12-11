# Project 13: Count Flow Meter Pulses with an Interrupt

From *101 Arduino SCADA Projects*, Part II, Discrete Inputs.

Counts pulses two ways at once, by interrupt and by polling, and turns the interrupt count into a rate and a total.

**Boards:** Uno R3

## Wiring

pulse source to D2 (INT0). For the test, jumper D9 to D2.

## Console commands

"gen <hz>" starts the test generator on D9 (31 to 5000), "gen 0" stops it, "flow" prints the numbers, "clr" zeroes.

## Files

- `config.h`
- `p013-pulse-count.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p013-pulse-count
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p013-pulse-count
```
