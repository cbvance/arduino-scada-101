# Project 75: A Real Time Clock

From *101 Arduino SCADA Projects*, Part VII, Networks and IIoT.

The edge node of Project 74, with a clock that keeps running when the power is off. A DS3231 on the I2C pins gives the time at power-up, before the network is there, and NTP corrects both clocks when it can.

**Boards:** Uno R4 WiFi

## Wiring

DS3231 module VCC -> 5 V, GND -> GND, SDA -> A4, SCL -> A5.

## Console commands

"st"; "tags"; "time" shows both clocks; "rtc set" writes the present time into the chip by hand; "link 0", "link 1".

## Files

- `config.h`
- `p075-rtc.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `mbrtu.h`, `poller.h`, `net.h`, `secrets.example.h`, `mqtt.h`, `spb.h`, `clock.h`, `edge.h`, `spbnode.h`, `ds3231.h`

## Before the first build

This sketch includes `secrets.h`, which is not in the repository. Copy
`secrets.example.h` to `secrets.h` in this folder and put your own network
name and passwords in it. `tools/compile-all.sh` makes the copy if there
is none.

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p075-rtc
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p075-rtc
```
