# Project 77: CAN Bus with the MCP2515 (the base)

From *101 Arduino SCADA Projects*, Part VII, Networks and IIoT.

The listening end of the CAN bus. It takes the level of tank T-200 from frame 0x120, and decides from the heartbeat frame 0x720 whether the tank node is still there.

**Boards:** Uno R4 WiFi

## Wiring

MCP2515 module as config.h, VCC 5 V, GND. CANH to CANH and CANL to CANL. A 120 ohm terminator at each end of the pair: most modules have one behind a jumper.

## Console commands

"st"; "show 1" print every frame, "show 0"; "loop 1" loopback self-test, "loop 0".

## Files

- `config.h`
- `p077-can-base.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `mcp2515.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p077-can-base
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p077-can-base
```
