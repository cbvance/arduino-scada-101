# Project 60: Function Codes One at a Time

From *101 Arduino SCADA Projects*, Part VI, Modbus.

One Modbus request at a time, typed at the console, with every byte shown in both directions. The tool for learning the function codes, and for the first hour with any new device.

**Boards:** Uno R4 WiFi

## Wiring

The sketch header gives no wiring for this project. See the book.

## Console commands

This sketch adds no console commands.

## Files

- `config.h`
- `p060-workbench.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `mbrtu.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p060-workbench
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p060-workbench
```
