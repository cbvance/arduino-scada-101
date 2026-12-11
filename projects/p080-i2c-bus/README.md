# Project 80: A Sensor Bus on I2C

From *101 Arduino SCADA Projects*, Part VII, Networks and IIoT.

Several devices on one pair of wires inside the panel. A temperature and humidity sensor and the real time clock share the I2C bus. The sketch finds what is on the bus, reads the climate in the panel, and warns before water condenses in it.

**Boards:** Uno R4 WiFi

## Wiring

SHT31 module and DS3231 module, each VCC -> 5 V (or 3.3 V if the module asks for it), GND, SDA -> A4, SCL -> A5.

## Console commands

"st"; "scan" list every address that answers; "free" clock a stuck bus free.

## Notes from the sketch header

Tags: TT_900 panel temperature, MT_900 humidity, TDP_900 dew point.

## Files

- `config.h`
- `p080-i2c-bus.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `net.h`, `secrets.example.h`, `clock.h`, `ds3231.h`

## Before the first build

This sketch includes `secrets.h`, which is not in the repository. Copy
`secrets.example.h` to `secrets.h` in this folder and put your own network
name and passwords in it. `tools/compile-all.sh` makes the copy if there
is none.

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p080-i2c-bus
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p080-i2c-bus
```
