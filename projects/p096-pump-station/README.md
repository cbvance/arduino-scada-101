# Project 96: The Pump Station RTU

From *101 Arduino SCADA Projects*, Part X, Capstone: Pecan Flat.

The firmware of Pecan Flat RTU-1 as it goes to site. It is the station of Project 92, complete, with two things added for the site: an interlock that the master may ask for (IL-1, tank high: pumps inhibited), and its own history where the master can read it. Register map version 2: Appendix A.

**Boards:** Uno R3

## Wiring

Bench: as Project 93. Nothing is wired.

## Console commands

the commands of Project 92, and "il"    the interlock: asked for, in force, why the pumps are held IL-1 is in force only while the master is being watched and is there. If the master goes, the inhibit goes with it: this station cannot see the tank, and will not stay stopped on old news.

## Files

- `config.h`
- `p096-pump-station.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`, `outputs.h`, `analog.h`, `ads1115.h`, `loop420.h`, `logic.h`, `station.h`, `pecanflat.h`, `modbus.h`, `stationmap.h`, `mbserver.h`, `mbrtu.h`, `retain.h`, `watchdog.h`, `powerfail.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p096-pump-station
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p096-pump-station
```
