# Project 50: Alarms with Deadband and Delay

From *101 Arduino SCADA Projects*, Part V, Control Logic.

High and low level alarms that do not chatter.

**Boards:** Uno R3

## Wiring

Bench: Part V wiring. The signal generator on LT_100 sets the level.

## Console commands

"al" lists the alarms, "db <ft>" sets the deadband, "dly <s>" sets the delay, "wob <0|1>" adds a test wobble of half a foot each way, twice a second, "clr" zeroes the counts.

## Files

- `config.h`
- `p050-alarms.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`, `outputs.h`, `analog.h`, `ads1115.h`, `loop420.h`, `logic.h`, `station.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p050-alarms
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p050-alarms
```
