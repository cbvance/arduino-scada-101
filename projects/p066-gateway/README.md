# Project 66: An RTU to TCP Gateway

From *101 Arduino SCADA Projects*, Part VI, Modbus.

A Modbus TCP to RTU gateway. A request arrives on the network, the unit number in it picks a device on the RS-485 cable, and the answer goes back the way the request came.

**Boards:** Uno R4 WiFi

## Wiring

RS-485 as Project 55. Network as Project 64.

## Console commands

"st"; "trace 1" print each transaction, "trace 0".

## Notes from the sketch header

Units: 1 the station, 2 the drive, 1 to 247 anything on the cable. 255 and 0 are the gateway itself (gwmap.h).

## Files

- `config.h`
- `p066-gateway.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `net.h`, `secrets.example.h`, `gwmap.h`, `mbserver.h`, `mbtcp.h`, `mbrtu.h`

## Before the first build

This sketch includes `secrets.h`, which is not in the repository. Copy
`secrets.example.h` to `secrets.h` in this folder and put your own network
name and passwords in it. `tools/compile-all.sh` makes the copy if there
is none.

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p066-gateway
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p066-gateway
```
