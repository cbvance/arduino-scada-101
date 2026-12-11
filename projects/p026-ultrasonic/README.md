# Project 26: Ultrasonic Tank Level

From *101 Arduino SCADA Projects*, Part III, Analog Inputs.

Tank level from the echo time of a JSN-SR04T.

**Boards:** Uno R3

## Wiring

sensor board 5V, GND, Trig to D8, Echo to D3. The echo is timed by an interrupt on both edges, so the scan never waits for sound. The middle of the last five readings is used.

## Console commands

"pv" prints distance, level, quality. "h <inches>" sets the mounting height above the tank bottom. "temp <deg F>" sets the air temperature.

## Files

- `config.h`
- `p026-ultrasonic.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `analog.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p026-ultrasonic
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p026-ultrasonic
```
