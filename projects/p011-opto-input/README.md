# Project 11: An Opto-Isolated 24 Volt Input

From *101 Arduino SCADA Projects*, Part II, Discrete Inputs.

A 24 V field signal read through an optocoupler.

**Boards:** Uno R3

## Wiring

Field side: TB1-3 - R1 4.7k - PC817 pin 1. PC817 pin 2 - TB1-7. R2 560 ohm and a reversed 1N4148 across pins 1 and 2.

Logic side: PC817 pin 4 - D4 (internal pull-up). Pin 3 - GND. 24 V present turns the transistor on and pulls D4 LOW.

## Console commands

This sketch adds no console commands.

## Files

- `config.h`
- `p011-opto-input.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p011-opto-input
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p011-opto-input
```
