# Project 42: Output Fail States

From *101 Arduino SCADA Projects*, Part IV, Outputs and Final Elements.

A proof-of-life pulse for the controller healthy relay, a stored safe value for the analog output, and two commands that hang the program on purpose.

**Boards:** Uno R3

## Wiring

D12 - C1 1 uF - node. D1 from GND to node (band at node). D2 from node to gate (band at gate). C2 1 uF and R1 470k from gate to source. The MOSFET switches the coil of KH, fed from F4. A KH contact is in the output power feed after the E-stop chain. Relay module IN1 D8 (P101_START). MCP4725 as Project 34.

## Console commands

"out P101_START <0|1>", "ao <percent>", "store <percent>", "hang <0|1>" stops the program with the alive pin low or high.

## Files

- `config.h`
- `p042-fail-states.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `outputs.h`, `aout.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p042-fail-states
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p042-fail-states
```
