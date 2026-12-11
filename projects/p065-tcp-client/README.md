# Project 65: A Modbus TCP Client

From *101 Arduino SCADA Projects*, Part VI, Modbus.

A Modbus TCP client. Once a second it reads the input registers of the Uno R4 WiFi over the network and prints them. It keeps one connection open and opens it again if it drops.

**Boards:** ESP32

## Wiring

The sketch header gives no wiring for this project. See the book.

## Console commands

"st"; "led 1" and "led 0" write coil 0 of the server.

## Files

- `config.h`
- `p065-tcp-client.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `net.h`, `secrets.example.h`, `mbtcp.h`

## Before the first build

This sketch includes `secrets.h`, which is not in the repository. Copy
`secrets.example.h` to `secrets.h` in this folder and put your own network
name and passwords in it. `tools/compile-all.sh` makes the copy if there
is none.

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

ESP32:

```
arduino-cli compile --fqbn esp32:esp32:esp32 projects/p065-tcp-client
arduino-cli upload -p COM5 --fqbn esp32:esp32:esp32 projects/p065-tcp-client
```
