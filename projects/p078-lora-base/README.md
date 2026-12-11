# Project 78: LoRa Telemetry Between Two Nodes (the base)

From *101 Arduino SCADA Projects*, Part VII, Networks and IIoT.

The receiving end of the radio link. It prints each packet with its signal strength, counts the ones that never came, and marks the level old when the tank has been silent too long.

**Boards:** Uno R4 WiFi

## Wiring

radio module as config.h. Antenna connected.

## Console commands

"st".

## Files

- `config.h`
- `p078-lora-base.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `sx1276.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p078-lora-base
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p078-lora-base
```
