# Project 69: Publish to MQTT

From *101 Arduino SCADA Projects*, Part VII, Networks and IIoT.

GW-1 reports Pecan Flat to an MQTT broker. It polls the station and the drive as before, and publishes a value only when the value has changed by more than its deadband.

**Boards:** Uno R4 WiFi

## Wiring

RS-485 as Project 55. The station runs p057-rtu-server and the Nano runs p059-drive-sim.

## Console commands

"st"; "tags".

## Notes from the sketch header

Topics: pecanflat/RTU1/LT_100     the value, as text, retained pecanflat/RTU1/status     "online" or "stale", retained pecanflat/GW1/status      "online", and by the will "offline" Set MQTT_HOST in config.h and the network in secrets.h.

## Files

- `config.h`
- `p069-mqtt-publish.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `mbrtu.h`, `poller.h`, `net.h`, `secrets.example.h`, `mqtt.h`, `edge.h`

## Before the first build

This sketch includes `secrets.h`, which is not in the repository. Copy
`secrets.example.h` to `secrets.h` in this folder and put your own network
name and passwords in it. `tools/compile-all.sh` makes the copy if there
is none.

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p069-mqtt-publish
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p069-mqtt-publish
```
