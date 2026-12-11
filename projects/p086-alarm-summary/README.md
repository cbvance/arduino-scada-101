# Project 86: An Alarm Summary

From *101 Arduino SCADA Projects*, Part VIII, Local HMI and Data.

The panel gains an alarm page. Every alarm of Pecan Flat is one line with a priority, a time, and a state, and it stays on the list until it has both gone away and been seen.

**Boards:** Uno R4 WiFi

## Wiring

Project 84, plus an LED and a 1 k resistor in series from A1 to 0 V: the horn.

## Console commands

Keys: D alarms    A next alarm    # acknowledge the one on line 1 C back      (and the keys of Project 84)

"st"; "alarms"; "ack"; "tags"; "time"; "key <k>".

## Files

- `config.h`
- `p086-alarm-summary.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `mbrtu.h`, `poller.h`, `net.h`, `secrets.example.h`, `clock.h`, `edge.h`, `lcd2004.h`, `keypad.h`, `entry.h`, `alarms.h`, `screens.h`

## Before the first build

This sketch includes `secrets.h`, which is not in the repository. Copy
`secrets.example.h` to `secrets.h` in this folder and put your own network
name and passwords in it. `tools/compile-all.sh` makes the copy if there
is none.

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p086-alarm-summary
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p086-alarm-summary
```
