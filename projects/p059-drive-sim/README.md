# Project 59: Poll Several Devices on One Cable (the drive)

From *101 Arduino SCADA Projects*, Part VI, Modbus.

A stand-in for the variable frequency drive of pump P-101, as a second Modbus RTU server on the cable. It ramps to the reference it is sent, reports what it is doing, and trips if the network goes quiet while it is running.

**Boards:** Nano, Uno R3

## Wiring

transceiver RO -> A2, DI -> D13, DE and RE -> D11 with 10 k to 0 V. 9600 baud, 8N1, address 2. HOLDING REGISTERS 0 control word: bit 0 run, bit 7 fault reset (on the rising edge) 1 speed reference, Hz x 10, 0 to 600 INPUT REGISTERS 0 device type, 2001    1 firmware, 100    2 status word 3 output frequency, Hz x 10    4 motor current, A x 10 5 fault code (0 none, 1 network lost)    6 heartbeat, seconds

## Console commands

"st".

## Notes from the sketch header

Status word: bit 0 ready, 1 running, 2 at speed, 3 faulted

## Files

- `config.h`
- `p059-drive-sim.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `mbserver.h`, `mbrtu.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Nano:

```
arduino-cli compile --fqbn arduino:avr:nano projects/p059-drive-sim
arduino-cli upload -p COM5 --fqbn arduino:avr:nano projects/p059-drive-sim
```

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p059-drive-sim
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p059-drive-sim
```
