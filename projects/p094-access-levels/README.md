# Project 94: Access Levels (the panel)

From *101 Arduino SCADA Projects*, Part IX, Hardening.

The panel of Project 88 now asks who is using it. Anyone may look. Acknowledging an alarm needs the operator's PIN, and changing a setpoint needs the supervisor's. Every login, every refusal, and every lockout goes in the journal.

**Boards:** Uno R4 WiFi

## Wiring

Project 88. Nothing is added. Keys, on the overview:  * then a PIN then #   log in * when logged in      log out (and the keys of Projects 84, 86, and 88)

## Console commands

the commands of Project 88, and "who".

## Files

- `config.h`
- `p094-access-levels.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `mbrtu.h`, `poller.h`, `net.h`, `secrets.example.h`, `clock.h`, `edge.h`, `lcd2004.h`, `keypad.h`, `entry.h`, `alarms.h`, `events.h`, `screens.h`, `access.h`, `watchdog.h`

## Before the first build

This sketch includes `secrets.h`, which is not in the repository. Copy
`secrets.example.h` to `secrets.h` in this folder and put your own network
name and passwords in it. `tools/compile-all.sh` makes the copy if there
is none.

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p094-access-levels
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p094-access-levels
```
