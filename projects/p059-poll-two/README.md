# Project 59: Poll Several Devices on One Cable (the client)

From *101 Arduino SCADA Projects*, Part VI, Modbus.

One client, two servers, one cable. The client works through a list: read the station, read the drive, write the drive. It carries the speed reference from the station to the drive, which is how P-101 comes to be commanded over Modbus.

**Boards:** Uno R4 WiFi

## Wiring

Devices: address 1 the station (p057-rtu-server), address 2 the drive (p059-drive-sim).

## Console commands

"st" scores for each device; "v" the values.

## Files

- `config.h`
- `p059-poll-two.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `mbrtu.h`, `poller.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p059-poll-two
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p059-poll-two
```
