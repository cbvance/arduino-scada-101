# Project 55: Wire an RS-485 Network (far end)

From *101 Arduino SCADA Projects*, Part VI, Modbus.

The far end of the first RS-485 link. It listens for a line of text and sends it back with ACK in front.

**Boards:** Uno R3, Nano

## Wiring

transceiver RO -> A2, DI -> D13, DE and RE -> D11 with a 10 k resistor from D11 to 0 V. A and B to TB1-17 and TB1-18. The other end runs p055-rs485-ping.

## Console commands

"st".

## Files

- `config.h`
- `p055-rs485-echo.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p055-rs485-echo
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p055-rs485-echo
```

Nano:

```
arduino-cli compile --fqbn arduino:avr:nano projects/p055-rs485-echo
arduino-cli upload -p COM5 --fqbn arduino:avr:nano projects/p055-rs485-echo
```
