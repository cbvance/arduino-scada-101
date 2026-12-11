# Project 85: A Web HMI

From *101 Arduino SCADA Projects*, Part VIII, Local HMI and Data.

GW-1 serves an operator screen to any browser on the network. No software is installed on the computer or the phone that shows it. The page reads the JSON addresses of Project 76 once a second and can change the three setpoints.

**Boards:** Uno R4 WiFi

## Wiring

RS-485 as Project 55. Nothing else. Open http://<address of GW-1>/ in a browser. There is no password.

## Console commands

"st"; "tags"; "time".

## Files

- `config.h`
- `p085-web-hmi.ino`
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
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p085-web-hmi
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p085-web-hmi
```
