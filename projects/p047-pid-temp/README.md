# Project 47: PID Temperature Control

From *101 Arduino SCADA Projects*, Part V, Control Logic.

A PID controller holds the temperature of a resistor by switching it on for part of every two seconds.

**Boards:** Uno R3

## Wiring

MAX31855 VIN 5 V, GND, CS D5, CLK D6, DO D7 (bit-banged, so the SPI pins stay free). Thermocouple taped to the heater resistor. Heater: 220 ohm 5 W across LOAD+ and LOAD- of switch board channel 1, gate on D9, with a pilot light across it. D12 keeps KH in, as in every Part V sketch. The resistor gets hot enough to burn. Do not leave it unattended.

## Console commands

"sp <deg F>", "auto", "man <percent>", "kc <n>", "ti <s>", "td <s>", "pv", "log".

## Files

- `config.h`
- `p047-pid-temp.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`, `outputs.h`, `logic.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p047-pid-temp
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p047-pid-temp
```
