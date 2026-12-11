# Project 43: A State Machine for a Pump

From *101 Arduino SCADA Projects*, Part V, Control Logic.

One pump as a state machine with proof of running.

**Boards:** Uno R3

## Wiring

Bench: Part V wiring, I/O list revision E (see station.h).

## Console commands

"start", "stop", "rst", "st".

## Files

- `config.h`
- `p043-pump-state.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`, `outputs.h`, `analog.h`, `ads1115.h`, `loop420.h`, `logic.h`, `station.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p043-pump-state
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p043-pump-state
```
