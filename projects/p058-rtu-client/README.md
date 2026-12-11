# Project 58: A Modbus RTU Client

From *101 Arduino SCADA Projects*, Part VI, Modbus.

A Modbus RTU client. Once a second it reads the 30 input registers of the station in one request and prints what they mean. It never waits for the answer.

**Boards:** Uno R4 WiFi

## Wiring

as Project 55. The station runs p057-rtu-server.

## Console commands

"st" counters; "raw 1" also print every frame, "raw 0".

## Files

- `config.h`
- `p058-rtu-client.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `mbrtu.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p058-rtu-client
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p058-rtu-client
```
