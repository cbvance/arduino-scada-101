# Project 54: Fail Safe on Fault

From *101 Arduino SCADA Projects*, Part V, Control Logic.

What the station does when it cannot trust its own level measurement, and an alarm output that reports a dead controller.

**Boards:** Uno R3

## Wiring

Bench: Part V wiring, with the alarm circuit changed: the light moves from the NO contact of K3 to the NC contact, K3 COM is fed from F4 directly, and a normally closed contact of KH is wired in parallel. K3 is held in while the station is healthy. The light comes on when K3 drops or when KH drops.

## Console commands

"st", "rst".

## Notes from the sketch header

Normal control: lead and lag on LT_100, as Project 45. Float backup, while LT_100 is bad: both pumps start when the high float LSH_100 opens and stop when the low float LSL_100 opens.

## Files

- `config.h`
- `p054-fail-safe.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`, `outputs.h`, `analog.h`, `ads1115.h`, `loop420.h`, `logic.h`, `station.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p054-fail-safe
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p054-fail-safe
```
