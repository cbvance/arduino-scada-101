# Project 78: LoRa Telemetry Between Two Nodes (the tank node)

From *101 Arduino SCADA Projects*, Part VII, Networks and IIoT.

The level of tank T-200, sent by radio every five seconds. Eight bytes, a tenth of a second on the air, and then the radio is quiet. No cable and no network.

**Boards:** Nano, Uno R3

## Wiring

radio module as config.h, powered as its maker says. A potentiometer on A0 stands in for the level transmitter LT_200.

## Console commands

"st".

## Notes from the sketch header

Packet: 'P' 'F' node sequence level-high level-low quality spare

## Files

- `config.h`
- `p078-lora-tank.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `sx1276.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Nano:

```
arduino-cli compile --fqbn arduino:avr:nano projects/p078-lora-tank
arduino-cli upload -p COM5 --fqbn arduino:avr:nano projects/p078-lora-tank
```

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p078-lora-tank
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p078-lora-tank
```
