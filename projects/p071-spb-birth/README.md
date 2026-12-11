# Project 71: Sparkplug B Birth and Death

From *101 Arduino SCADA Projects*, Part VII, Networks and IIoT.

GW-1 joins a Sparkplug B system. It leaves a death certificate with the broker, announces itself and each device it can reach with a birth certificate, and then says nothing more.

**Boards:** Uno R4 WiFi

## Wiring

The sketch header gives no wiring for this project. See the book.

## Console commands

"st"; "tags"; "time".

## Notes from the sketch header

Topics: spBv1.0/PecanFlat/NBIRTH/GW1, .../NDEATH/GW1, .../DBIRTH/GW1/RTU1, .../DBIRTH/GW1/VFD101, .../DDEATH/GW1/<device>

Watch with: python tools/mqtt.py spb BROKER

## Files

- `config.h`
- `p071-spb-birth.ino`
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
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p071-spb-birth
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p071-spb-birth
```
