# Project 100: Alarm Callout

From *101 Arduino SCADA Projects*, Part X, Capstone: Pecan Flat.

The master of Project 98, and one thing more. When an alarm that matters has gone unacknowledged for a minute, it asks for a person, and keeps asking until one answers by name. This is the firmware of GW-1 as it goes to site.

**Boards:** Uno R4 WiFi

## Wiring

The sketch header gives no wiring for this project. See the book.

## Console commands

the commands of Project 98, and "call".

## Notes from the sketch header

On the PC: python callout.py run BROKER ... (see tools/callout.py).

## Files

- `ca.h`
- `config.h`
- `p100-callout.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `net.h`, `secrets.example.h`, `mbserver.h`, `mbtcp.h`, `mbrtu.h`, `poller.h`, `site.h`, `mqtt.h`, `callout.h`

## Before the first build

This sketch includes `secrets.h`, which is not in the repository. Copy
`secrets.example.h` to `secrets.h` in this folder and put your own network
name and passwords in it. `tools/compile-all.sh` makes the copy if there
is none.

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p100-callout
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p100-callout
```
