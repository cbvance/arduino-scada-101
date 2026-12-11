# Project 92: Ride Through a Brownout

From *101 Arduino SCADA Projects*, Part IX, Hardening.

The station of Project 91, made ready for the supply to fail. It watches the 24 V bus, and when the bus goes it has about a second on its hold-up capacitor: it stops the pumps in good order, saves its totals, and records that it did. When power returns it waits before starting anything.

**Boards:** Uno R3

## Wiring

Bench: Project 57, plus a diode and a capacitor ahead of the buck converter. See the book. A0 already reads the bus (Project 5).

## Console commands

the commands of Project 91, and "pw"    the bus voltage and the state of the supply watch "life"  the kept record: starts, bites, power cuts, totals

## Files

- `config.h`
- `p092-brownout-station.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`, `outputs.h`, `analog.h`, `ads1115.h`, `loop420.h`, `logic.h`, `station.h`, `pecanflat.h`, `modbus.h`, `stationmap.h`, `mbserver.h`, `mbrtu.h`, `retain.h`, `watchdog.h`, `powerfail.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p092-brownout-station
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p092-brownout-station
```
