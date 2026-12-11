# Project 91: The Watchdog Timer

From *101 Arduino SCADA Projects*, Part IX, Hardening.

The station firmware of Project 87, with the watchdog timer inside the microcontroller armed. If the program stops, the processor is reset within two seconds, the station starts again with its kept setpoints, and it says why it started.

**Boards:** Uno R3

## Wiring

Bench: as Project 57. Nothing is added.

## Console commands

the commands of Project 87, and "wd"     why it started, and the watchdog's counters "hang"   stops the whole program, to prove the watchdog "stall"  stops inside the control task "skip"   stops calling the control task, while all else runs

## Files

- `config.h`
- `p091-watchdog-station.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`, `outputs.h`, `analog.h`, `ads1115.h`, `loop420.h`, `logic.h`, `station.h`, `pecanflat.h`, `modbus.h`, `stationmap.h`, `mbserver.h`, `mbrtu.h`, `retain.h`, `watchdog.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p091-watchdog-station
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p091-watchdog-station
```
