# Project 87: Retain Setpoints Through a Power Loss (the station)

From *101 Arduino SCADA Projects*, Part VIII, Local HMI and Data.

The station firmware of Project 57, with one addition. The setpoints written to it over Modbus are still there after the power has been off.

**Boards:** Uno R3

## Wiring

Bench: as Project 57. Nothing is added.

## Console commands

"st"; "mb"; "map"; "get <c|d|h|i> <address>"; "keep" shows the record; "forget" spoils both copies, so that the next power-up starts from the defaults in the sketch.

## Notes from the sketch header

Kept: holding registers 0 to 5 and 7 (the levels, the alarm limits, the speed, the watch time). Not kept: the heartbeat.

## Files

- `config.h`
- `p087-retain-station.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`, `outputs.h`, `analog.h`, `ads1115.h`, `loop420.h`, `logic.h`, `station.h`, `pecanflat.h`, `modbus.h`, `stationmap.h`, `mbserver.h`, `mbrtu.h`, `retain.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p087-retain-station
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p087-retain-station
```
