# Project 98: The Polling Master

From *101 Arduino SCADA Projects*, Part X, Capstone: Pecan Flat.

GW-1 as the master of the site. It polls the station, the tank, and the drive in turn on one cable. It carries one interlock between them: tank high, pumps inhibited (IL-1). It keeps the list of alarms for the whole site. And it is still the gateway of Project 68, so a SCADA system reaches all of it.

**Boards:** Uno R4 WiFi

## Wiring

The sketch header gives no wiring for this project. See the book.

## Console commands

"st"; "alarms"; "ack" or "ack <number>"; "bypass 1" and "bypass 0"; "trace 1", "trace 0".

## Notes from the sketch header

Units for a SCADA client: 1 the station, 2 the drive, 3 the tank, 255 this master (its map is at the head of site.h).

## Files

- `config.h`
- `p098-polling-master.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `net.h`, `secrets.example.h`, `mbserver.h`, `mbtcp.h`, `mbrtu.h`, `poller.h`, `site.h`

## Before the first build

This sketch includes `secrets.h`, which is not in the repository. Copy
`secrets.example.h` to `secrets.h` in this folder and put your own network
name and passwords in it. `tools/compile-all.sh` makes the copy if there
is none.

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p098-polling-master
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p098-polling-master
```
