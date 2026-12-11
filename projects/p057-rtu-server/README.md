# Project 57: A Modbus RTU Server

From *101 Arduino SCADA Projects*, Part VI, Modbus.

Pecan Flat RTU-1 as a Modbus RTU server. This is the station firmware for the rest of Part VI.

**Boards:** Uno R3

## Wiring

Bench: Part V wiring, plus the RS-485 transceiver of Project 55: RO -> A2, DI -> D13, DE and RE -> D11. 9600 baud, 8N1, address 1. The map is in stationmap.h and in Appendix A of the book.

## Console commands

"st"; "mb" prints the port counters; "map"; "get <c|d|h|i> <address>".

## Files

- `config.h`
- `p057-rtu-server.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`, `outputs.h`, `analog.h`, `ads1115.h`, `loop420.h`, `logic.h`, `station.h`, `pecanflat.h`, `modbus.h`, `stationmap.h`, `mbserver.h`, `mbrtu.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p057-rtu-server
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p057-rtu-server
```
