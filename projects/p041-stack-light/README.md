# Project 41: Stack Light and Horn

From *101 Arduino SCADA Projects*, Part IV, Outputs and Final Elements.

A stack light and horn run to ISA-18.1 sequence A.

**Boards:** Uno R3

## Wiring

relay module IN1 D8 red, IN2 D9 amber, IN3 D10 green, IN4 D11 horn. Active low. NO contacts feed the lamps and buzzer from the output power terminal. Alarm switch TB1-3 (D4), warning switch TB1-4 (D5), acknowledge button TB1-5 (D6), each to TB1-7.

## Console commands

"lt" lamp test, "st" states.

## Files

- `config.h`
- `p041-stack-light.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`, `outputs.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p041-stack-light
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p041-stack-light
```
