# Project 83: A TFT Touch HMI

From *101 Arduino SCADA Projects*, Part VIII, Local HMI and Data.

An operator panel that is its own device. An ESP32 with a 2.8 in touch screen joins the network, listens to the broker of Part VII, draws the station, and can ask for the lead start level to be changed. It is wired to nothing but its supply.

**Boards:** ESP32

## Wiring

The bench: GW-1 runs p070-mqtt-commands; Mosquitto runs on the PC.

see config.h. The module is a 3.3 V part: do not use it on a 5 V board.

## Console commands

"st"; "cal" calibrates the touch panel; "touch" prints each touch.

## Files

- `config.h`
- `p083-tft-hmi.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `net.h`, `secrets.example.h`, `mqtt.h`, `font5x7.h`, `ili9341.h`, `xpt2046.h`

## Before the first build

This sketch includes `secrets.h`, which is not in the repository. Copy
`secrets.example.h` to `secrets.h` in this folder and put your own network
name and passwords in it. `tools/compile-all.sh` makes the copy if there
is none.

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

ESP32:

```
arduino-cli compile --fqbn esp32:esp32:esp32 projects/p083-tft-hmi
arduino-cli upload -p COM5 --fqbn esp32:esp32:esp32 projects/p083-tft-hmi
```
