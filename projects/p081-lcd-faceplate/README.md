# Project 81: A 20 x 4 LCD Faceplate

From *101 Arduino SCADA Projects*, Part VIII, Local HMI and Data.

A 20 x 4 LCD on GW-1 shows Pecan Flat: the level, the flow, the pumps, the selector, and whether any of it can be believed.

**Boards:** Uno R4 WiFi

## Wiring

RS-485 as Project 55. LCD backpack on A4 (SDA), A5 (SCL). The station runs p057-rtu-server.

## Console commands

"st"; "tags"; "scan" lists the I2C addresses that answer.

## Files

- `config.h`
- `p081-lcd-faceplate.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `mbrtu.h`, `poller.h`, `edge.h`, `lcd2004.h`, `screens.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p081-lcd-faceplate
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p081-lcd-faceplate
```
