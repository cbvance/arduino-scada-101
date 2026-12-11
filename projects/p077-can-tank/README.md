# Project 77: CAN Bus with the MCP2515 (the tank node)

From *101 Arduino SCADA Projects*, Part VII, Networks and IIoT.

A remote node on a CAN bus. It reports the level of tank T-200 twice a second and a heartbeat once a second. Nobody asks it to. On CAN a node speaks when it has something to say.

**Boards:** Nano, Uno R3

## Wiring

MCP2515 module as config.h, VCC 5 V, GND. CANH to CANH and CANL to CANL of the other module. A potentiometer on A0 stands in for the level transmitter LT_200.

## Console commands

"st"; "loop 1" loopback self-test (no bus needed), "loop 0".

## Notes from the sketch header

Frames: 0x120  LT_200: level ft x 100 (2 bytes), quality, counter 0x720  heartbeat of this node: state (5 = running)

## Files

- `config.h`
- `p077-can-tank.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `mcp2515.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Nano:

```
arduino-cli compile --fqbn arduino:avr:nano projects/p077-can-tank
arduino-cli upload -p COM5 --fqbn arduino:avr:nano projects/p077-can-tank
```

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p077-can-tank
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p077-can-tank
```
