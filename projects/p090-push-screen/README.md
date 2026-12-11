# Project 90: Report by Exception to the Screen

From *101 Arduino SCADA Projects*, Part VIII, Local HMI and Data.

The web screen of Project 85, turned round. The browser asks once and keeps the connection open. GW-1 sends each value when it changes, and otherwise only a short "still here". This is report by exception, carried to the glass.

**Boards:** Uno R4 WiFi

## Wiring

RS-485 as Project 55. Nothing else. Open http://<address of GW-1>/ in a browser. To see the stream itself:  curl -N http://<address>/api/v1/stream

## Console commands

"st"; "tags"; "time".

## Files

- `config.h`
- `p090-push-screen.ino`
- `page.h`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `mbrtu.h`, `poller.h`, `net.h`, `secrets.example.h`, `clock.h`, `edge.h`, `httpd.h`, `webapi.h`

## Before the first build

This sketch includes `secrets.h`, which is not in the repository. Copy
`secrets.example.h` to `secrets.h` in this folder and put your own network
name and passwords in it. `tools/compile-all.sh` makes the copy if there
is none.

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p090-push-screen
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p090-push-screen
```
