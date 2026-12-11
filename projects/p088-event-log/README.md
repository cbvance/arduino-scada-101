# Project 88: A Time-Stamped Event Log

From *101 Arduino SCADA Projects*, Part VIII, Local HMI and Data.

A journal. Every alarm, every return to normal, every acknowledgment, every value an operator entered and what the station said to it, every loss of the cable: one numbered line each, with the time it happened, on the panel and on the card.

**Boards:** Uno R4 WiFi

## Wiring

Project 86, plus the SD card module of Project 79.

## Console commands

Keys: B journal    A older    B newer    C back

"st"; "events"; "alarms"; "ack"; "tags"; "time"; "key <k>".

## Files

- `config.h`
- `p088-event-log.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `mbrtu.h`, `poller.h`, `net.h`, `secrets.example.h`, `clock.h`, `edge.h`, `lcd2004.h`, `keypad.h`, `entry.h`, `alarms.h`, `events.h`, `screens.h`

## Before the first build

This sketch includes `secrets.h`, which is not in the repository. Copy
`secrets.example.h` to `secrets.h` in this folder and put your own network
name and passwords in it. `tools/compile-all.sh` makes the copy if there
is none.

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p088-event-log
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p088-event-log
```
