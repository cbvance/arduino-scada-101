# Project 38: Run a Stepper Motor

From *101 Arduino SCADA Projects*, Part IV, Outputs and Final Elements.

A stepper motor with a speed ramp and a home switch.

**Boards:** Uno R3

## Wiring

A4988 VDD 5 V, GND, VMOT to the output power terminal with 100 uF to GND. STEP D8, DIR D9, ENABLE D10 (low = enabled). RESET joined to SLEEP. Home switch from TB1-4 (D5) to TB1-7. Never connect or disconnect the motor with the driver powered.

## Console commands

"go <steps>" moves that many steps from the present target. "home" runs backward to the home switch and zeroes the count. "pos", "en <0|1>", "spd <steps/s>", "acc <steps/s/s>".

## Files

- `config.h`
- `p038-stepper.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p038-stepper
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p038-stepper
```
