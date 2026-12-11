# Project 51: Totalize Flow

From *101 Arduino SCADA Projects*, Part V, Control Logic.

Gallons pumped, from the flow signal and from the meter pulses, kept in a form that does not lose counts.

**Boards:** Uno R3

## Wiring

Bench: Part V wiring. The simulator on FT_100 sets the flow. Jumper D11 to D2: D11 is the test pulse source for FQ_100.

## Console commands

"tot" prints the totals, "set <gallons>" presets them, "gen <Hz>" starts the pulse source (0 stops it).

## Files

- `config.h`
- `p051-totalizer.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`, `outputs.h`, `analog.h`, `ads1115.h`, `loop420.h`, `logic.h`, `station.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p051-totalizer
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p051-totalizer
```
