# Project 52: Runtime Hours and Start Counts

From *101 Arduino SCADA Projects*, Part V, Control Logic.

Run time and starts for a pump, counted from the proof of running and kept through a power loss.

**Boards:** Uno R3

## Wiring

Bench: Part V wiring.

## Console commands

"start", "stop", "rst", "st", "clr". The record is written to EEPROM each time the pump stops. Project 87 covers retained data properly; address 16 is used here so that the calibration from Project 30 at address 0 is left alone.

## Files

- `config.h`
- `p052-runtime.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`, `outputs.h`, `analog.h`, `ads1115.h`, `loop420.h`, `logic.h`, `station.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p052-runtime
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p052-runtime
```
