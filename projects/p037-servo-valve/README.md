# Project 37: Position a Valve with a Servo

From *101 Arduino SCADA Projects*, Part IV, Outputs and Final Elements.

A hobby servo as a control valve actuator, with a rate limit. The pulse is made by Timer 1, not by the program.

**Boards:** Uno R3

## Wiring

servo supply to the 5 V bus, ground to GND, signal to D9. 100 uF across the servo supply at the servo.

## Console commands

"pos <percent>", "rate <percent per second>", "pv".

## Files

- `config.h`
- `p037-servo-valve.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p037-servo-valve
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p037-servo-valve
```
