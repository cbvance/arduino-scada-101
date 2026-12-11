# Project 95: TLS on MQTT

From *101 Arduino SCADA Projects*, Part IX, Hardening.

The edge node of Project 70, talking to a broker that has been closed up. The connection is inside TLS, GW-1 checks that the broker is the real one, GW-1 gives a name and a password, and the broker lets each name publish only what it should.

**Boards:** Uno R4 WiFi

## Wiring

as Project 70. Nothing is added.

## Console commands

"st"; "tags".

## Notes from the sketch header

Before uploading: run tools/make-certs.sh, copy the ca.h it makes into this folder over the placeholder, and set MQTT_USER and MQTT_PASS in secrets.h. Start Mosquitto with mosquitto-secure.conf.

## Files

- `ca.h`
- `config.h`
- `p095-mqtt-tls.ino`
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
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p095-mqtt-tls
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p095-mqtt-tls
```
