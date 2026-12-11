# Project 63: A Modbus Sniffer

From *101 Arduino SCADA Projects*, Part VI, Modbus.

Listens to a Modbus RTU cable and prints every frame with the time since the one before, whether its CRC is good, and what it says. It never transmits: its driver is wired off.

**Boards:** ESP32

## Wiring

The sketch header gives no wiring for this project. See the book.

## Console commands

"st" counters; "hex 0" hide the bytes, "hex 1" show them.

## Files

- `config.h`
- `p063-sniffer.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

ESP32:

```
arduino-cli compile --fqbn esp32:esp32:esp32 projects/p063-sniffer
arduino-cli upload -p COM5 --fqbn esp32:esp32:esp32 projects/p063-sniffer
```
