# Project 45: Lead and Lag Pump Alternation

From *101 Arduino SCADA Projects*, Part V, Control Logic.

Two pumps share the duty and take turns as lead.

**Boards:** Uno R3

## Wiring

Bench: Part V wiring. The signal generator on LT_100 sets the level. Lead starts at 8.0 ft, lag at 10.0 ft, both stop at 4.0 ft.

## Console commands

"st", "rst".

## Files

- `config.h`
- `p045-lead-lag.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`, `outputs.h`, `analog.h`, `ads1115.h`, `loop420.h`, `logic.h`, `station.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p045-lead-lag
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p045-lead-lag
```
