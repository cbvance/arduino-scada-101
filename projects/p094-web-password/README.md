# Project 94: Access Levels (the web page)

From *101 Arduino SCADA Projects*, Part IX, Hardening.

The web screen of Project 85, with one change. Reading is still open to anyone on the network. Changing a setpoint now needs a name and a password, which the browser asks for.

**Boards:** Uno R4 WiFi

## Wiring

RS-485 as Project 55. Nothing else. The name and password are in secrets.h as WEB_AUTH_B64. This is HTTP, not HTTPS: the password crosses the network where anyone on it can read it. It stops a mistake. It does not stop an attacker. See the book.

## Console commands

"st"; "tags"; "time".

## Files

- `config.h`
- `p094-web-password.ino`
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
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p094-web-password
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p094-web-password
```
