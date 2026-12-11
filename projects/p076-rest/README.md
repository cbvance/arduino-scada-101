# Project 76: A REST Endpoint

From *101 Arduino SCADA Projects*, Part VII, Networks and IIoT.

GW-1 answers questions over HTTP. Anything that can open a web address can read Pecan Flat as JSON: a script, a report, a spreadsheet, a browser. One address also accepts a setpoint.

**Boards:** Uno R4 WiFi

## Wiring

The sketch header gives no wiring for this project. See the book.

## Console commands

This sketch adds no console commands.

## Files

- `config.h`
- `p076-rest.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `mbrtu.h`, `poller.h`, `net.h`, `secrets.example.h`, `clock.h`, `edge.h`

## Before the first build

This sketch includes `secrets.h`, which is not in the repository. Copy
`secrets.example.h` to `secrets.h` in this folder and put your own network
name and passwords in it. `tools/compile-all.sh` makes the copy if there
is none.

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p076-rest
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p076-rest
```
