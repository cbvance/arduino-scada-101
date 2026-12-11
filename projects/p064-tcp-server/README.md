# Project 64: A Modbus TCP Server

From *101 Arduino SCADA Projects*, Part VI, Modbus.

A Modbus TCP server on port 502. The requests are the ones Part VI has used all along; only the envelope is new.

**Boards:** Uno R4 WiFi

## Wiring

The sketch header gives no wiring for this project. See the book.

## Console commands

"st".

## Notes from the sketch header

Before the first upload: copy secrets.example.h to secrets.h and put your network name and password in it. Test from the PC with tools/mbtcp.py.

## Files

- `config.h`
- `p064-tcp-server.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `net.h`, `secrets.example.h`, `gwmap.h`, `mbserver.h`, `mbtcp.h`

## Before the first build

This sketch includes `secrets.h`, which is not in the repository. Copy
`secrets.example.h` to `secrets.h` in this folder and put your own network
name and passwords in it. `tools/compile-all.sh` makes the copy if there
is none.

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p064-tcp-server
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p064-tcp-server
```
