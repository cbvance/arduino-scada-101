# Project 82: An OLED Trend

From *101 Arduino SCADA Projects*, Part VIII, Local HMI and Data.

A small OLED on GW-1 draws the level in the wet well over the last few minutes, with the start and stop levels drawn across it.

**Boards:** Uno R4 WiFi

## Wiring

RS-485 as Project 55. OLED on A4 (SDA), A5 (SCL). The station runs p057-rtu-server.

## Console commands

"st"; "tags"; "dump" prints the picture as text.

## Files

- `config.h`
- `p082-oled-trend.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `mbrtu.h`, `poller.h`, `edge.h`, `font5x7.h`, `ssd1306.h`, `trend.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p082-oled-trend
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p082-oled-trend
```
