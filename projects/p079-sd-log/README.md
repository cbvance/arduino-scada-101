# Project 79: Log to an SD Card

From *101 Arduino SCADA Projects*, Part VII, Networks and IIoT.

GW-1 keeps its own record. Once a minute, and at once when a pump or an alarm changes, it writes a line to a file on an SD card, stamped from the DS3231. It needs no network to do it.

**Boards:** Uno R4 WiFi

## Wiring

SD module as config.h, VCC 5 V. DS3231 as Project 75.

## Console commands

"st"; "ls"; "tail" the end of today's file; "eject" close the file so the card can be pulled, "mount".

## Notes from the sketch header

Files: one a day, named for the UTC date: 20261210.CSV

## Files

- `config.h`
- `p079-sd-log.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `mbrtu.h`, `poller.h`, `net.h`, `secrets.example.h`, `clock.h`, `ds3231.h`, `edge.h`

## Before the first build

This sketch includes `secrets.h`, which is not in the repository. Copy
`secrets.example.h` to `secrets.h` in this folder and put your own network
name and passwords in it. `tools/compile-all.sh` makes the copy if there
is none.

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p079-sd-log
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p079-sd-log
```
