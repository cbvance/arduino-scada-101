# Project 39: Motor Start, Stop, and Seal-In

From *101 Arduino SCADA Projects*, Part IV, Outputs and Final Elements.

The controller works a hardwired seal-in circuit with pulses, and proves the result from the starter's own contact.

**Boards:** Uno R3

## Wiring

relay module IN1 D8 (start), IN2 D9 (stop), active low. Channel 1 NO contact in parallel with the start button. Channel 2 NC contact in series with the stop button. M1 second pole from TB1-1 (A3, P101_RUN) to TB1-7.

## Console commands

"start", "stop", "st".

## Files

- `config.h`
- `p039-motor-start.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`, `outputs.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p039-motor-start
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p039-motor-start
```
