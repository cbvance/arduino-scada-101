# Project 28: Filter a Noisy Signal

From *101 Arduino SCADA Projects*, Part III, Analog Inputs.

One signal through three paths, and two test signals that measure what each filter does.

**Boards:** Uno R3

## Wiring

potentiometer ends to 5 V and TB1-7 (0 V), wiper to A1.

## Console commands

"pv" prints all three paths. "tau <seconds>" sets the time constant. "step"  applies 0 to 100 and times 63 and 95 percent. "spike" adds one sample 10 high and prints how far each path moved. "noise" prints peak to peak of raw and filtered over 5 seconds.

## Notes from the sketch header

Paths: raw. First-order filter. Median of three, then first-order.

## Files

- `config.h`
- `p028-filter.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `analog.h`, `filters.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p028-filter
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p028-filter
```
