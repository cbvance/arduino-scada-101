# Project 17: The Emergency Stop Chain

From *101 Arduino SCADA Projects*, Part II, Discrete Inputs.

Monitors a hardwired emergency stop chain, latches the trip, and refuses to run until the chain is healthy AND reset.

**Boards:** Uno R3

## Wiring

F4 load side - E-stop (NC) - door switch (NC) - output power terminal. A Project 11 input from that terminal to D5. Stand-in output on D8.

## Console commands

"run 1", "run 0", "rst", "st".

## Files

- `config.h`
- `p017-estop.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p017-estop
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p017-estop
```
