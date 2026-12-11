# Project 74: Timestamps from NTP

From *101 Arduino SCADA Projects*, Part VII, Networks and IIoT.

The edge node of Project 73, with the right time. It asks an NTP server at start and every hour, and corrects its clock. Every Sparkplug timestamp is now the real time, in UTC.

**Boards:** Uno R4 WiFi

## Wiring

The sketch header gives no wiring for this project. See the book.

## Console commands

"st"; "tags"; "time" shows the clock and the NTP score; "link 0", "link 1".

## Files

- `config.h`
- `p074-ntp.ino`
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
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p074-ntp
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p074-ntp
```
