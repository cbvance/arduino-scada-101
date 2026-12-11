# Project 68: Connect Ignition to the Bench

From *101 Arduino SCADA Projects*, Part VI, Modbus.

The gateway of Project 66 and the client of Project 67 in one program, sharing the cable. Ignition reaches every device through it. In between, it carries the speed reference to the drive and carries the SCADA heartbeat to the station.

**Boards:** Uno R4 WiFi

## Wiring

The sketch header gives no wiring for this project. See the book.

## Console commands

"st"; "trace 1", "trace 0".

## Notes from the sketch header

Units for Ignition: 1 the station, 2 the drive, 255 this gateway.

The SCADA heartbeat: Ignition writes a changing number to holding register 0 of unit 255. The gateway copies it to holding register 6 of the station. If Ignition stops, the number stops, and the station knows within its watch time. Tags for Ignition are in tags.json in this folder.

## Files

- `config.h`
- `p068-ignition.ino`
- `tags.json`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `net.h`, `secrets.example.h`, `gwmap.h`, `mbserver.h`, `mbtcp.h`, `mbrtu.h`, `poller.h`

## Before the first build

This sketch includes `secrets.h`, which is not in the repository. Copy
`secrets.example.h` to `secrets.h` in this folder and put your own network
name and passwords in it. `tools/compile-all.sh` makes the copy if there
is none.

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p068-ignition
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p068-ignition
```
