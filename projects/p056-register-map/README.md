# Project 56: Design the Register Map

From *101 Arduino SCADA Projects*, Part VI, Modbus.

The station program of Part V with its register map, and no network yet. The map is read and written from the console through the same six functions the Modbus server will use, so the map is proven before a single frame is sent.

**Boards:** Uno R3

## Wiring

Bench: Part V wiring. D11 and D13 now belong to the RS-485 port.

## Console commands

"st"; "map" prints every address; "get <c|d|h|i> <address>"; "set <address> <value>" writes a holding register; "coil <address> <0|1>".

## Files

- `config.h`
- `p056-register-map.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`, `outputs.h`, `analog.h`, `ads1115.h`, `loop420.h`, `logic.h`, `station.h`, `pecanflat.h`, `modbus.h`, `stationmap.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p056-register-map
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p056-register-map
```
