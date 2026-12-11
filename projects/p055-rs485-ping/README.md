# Project 55: Wire an RS-485 Network (near end)

From *101 Arduino SCADA Projects*, Part VI, Modbus.

The near end of the first RS-485 link. Once a second it sends a line and times the answer.

**Boards:** Uno R4 WiFi

## Wiring

transceiver RO -> D0, DI -> D1, DE and RE -> D2 with a 10 k resistor from D2 to 0 V. A and B to the cable. The bias resistors (560 ohm, A to 5 V and B to 0 V) are at this end. The other end runs p055-rs485-echo.

## Console commands

"st"; "de 0" release the line on time (normal), "de 1" release it too early, "de 2" hold it 50 ms too long.

## Files

- `config.h`
- `p055-rs485-ping.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p055-rs485-ping
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p055-rs485-ping
```
