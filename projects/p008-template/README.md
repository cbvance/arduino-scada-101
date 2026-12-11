# Project 8: The Code Repository and the Project Template

From *101 Arduino SCADA Projects*, Part I, The Bench.

The starting point for every later project. Banner, console, scan scheduler, heartbeat. Copy this folder, rename it, change FW_NAME in config.h, and add tasks.

**Boards:** Uno R3, Uno R4 WiFi, Nano, ESP32

## Wiring

The sketch header gives no wiring for this project. See the book.

## Console commands

This sketch adds no console commands.

## Files

- `config.h`
- `p008-template.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p008-template
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p008-template
```

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p008-template
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p008-template
```

Nano:

```
arduino-cli compile --fqbn arduino:avr:nano projects/p008-template
arduino-cli upload -p COM5 --fqbn arduino:avr:nano projects/p008-template
```

ESP32:

```
arduino-cli compile --fqbn esp32:esp32:esp32 projects/p008-template
arduino-cli upload -p COM5 --fqbn esp32:esp32:esp32 projects/p008-template
```
