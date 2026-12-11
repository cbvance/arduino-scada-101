# Project 70: Take Commands over MQTT

From *101 Arduino SCADA Projects*, Part VII, Networks and IIoT.

GW-1 takes setpoints from MQTT and passes them to the station, which may refuse them. It reports as Project 69.

**Boards:** Uno R4 WiFi

## Wiring

The sketch header gives no wiring for this project. See the book.

## Console commands

"st"; "tags".

## Notes from the sketch header

Commands: publish a number to   pecanflat/RTU1/set/SP_LeadStart (also SP_LagStart, SP_Stop). Not retained: a retained command is refused.

Results: pecanflat/RTU1/result   one line of text for each command

## Files

- `config.h`
- `p070-mqtt-commands.ino`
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
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p070-mqtt-commands
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p070-mqtt-commands
```
