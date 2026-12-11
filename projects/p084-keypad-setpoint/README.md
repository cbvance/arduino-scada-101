# Project 84: Setpoint Entry by Keypad

From *101 Arduino SCADA Projects*, Part VIII, Local HMI and Data.

A keypad beside the LCD. The operator picks a setpoint, types a new value, reads it back, and confirms it. The panel checks the value, sends it, and shows what the station said.

**Boards:** Uno R4 WiFi

## Wiring

Project 81, plus a 4 x 4 keypad on D3 to D9 and A0.

## Console commands

Keys: A setpoints, then A for the next one    C back or cancel 0-9 and * (the point) type a value      B back one # ENTER, and # again to confirm

"st"; "tags"; "key <k>" presses a key from the PC.

## Files

- `config.h`
- `p084-keypad-setpoint.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `mbrtu.h`, `poller.h`, `edge.h`, `lcd2004.h`, `keypad.h`, `entry.h`, `screens.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p084-keypad-setpoint
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p084-keypad-setpoint
```
