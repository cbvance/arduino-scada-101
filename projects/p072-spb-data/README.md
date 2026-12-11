# Project 72: Sparkplug B Data and Commands

From *101 Arduino SCADA Projects*, Part VII, Networks and IIoT.

A complete Sparkplug B edge node. After the births it sends DDATA by exception, using aliases, and it obeys two kinds of command: a rebirth request to the node, and a setpoint to the station.

**Boards:** Uno R4 WiFi

## Wiring

The sketch header gives no wiring for this project. See the book.

## Console commands

"st"; "tags"; "time".

## Notes from the sketch header

Commands: python tools/mqtt.py rebirth BROKER python tools/mqtt.py dcmd BROKER RTU1 SP_LeadStart 8.5

## Files

- `config.h`
- `p072-spb-data.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `mbrtu.h`, `poller.h`, `net.h`, `secrets.example.h`, `mqtt.h`, `spb.h`, `clock.h`, `edge.h`, `spbnode.h`

## Before the first build

This sketch includes `secrets.h`, which is not in the repository. Copy
`secrets.example.h` to `secrets.h` in this folder and put your own network
name and passwords in it. `tools/compile-all.sh` makes the copy if there
is none.

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p072-spb-data
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p072-spb-data
```
