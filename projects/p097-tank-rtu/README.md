# Project 97: The Tank RTU

From *101 Arduino SCADA Projects*, Part X, Capstone: Pecan Flat.

Pecan Flat RTU-2, at tank T-200. A second, smaller station built from the same files as the first: one level, two alarms, one float, on the same cable at address 3. It controls nothing. It measures, and it answers.

**Boards:** Uno R3

## Wiring

potentiometer wiper -> A0, with 100 k from A0 to 0 V. D4 -> the float contact -> 0 V (a jumper on the bench). RS-485 module: RO -> A2, DI -> D13, DE and RE -> D11.

## Console commands

"st"; "map"; "get <d|h|i> <address>"; "keep"; "wd"; "mb".

## Files

- `config.h`
- `p097-tank-rtu.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `inputs.h`, `analog.h`, `logic.h`, `modbus.h`, `mbserver.h`, `mbrtu.h`, `retain.h`, `watchdog.h`, `tank.h`, `tankmap.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p097-tank-rtu
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p097-tank-rtu
```
