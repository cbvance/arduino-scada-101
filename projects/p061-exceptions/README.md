# Project 61: Exception Responses

From *101 Arduino SCADA Projects*, Part VI, Modbus.

An automatic test of how the station refuses. It sends seventeen requests, most of them wrong on purpose, and checks each answer against the answer the specification requires.

**Boards:** Uno R4 WiFi

## Wiring

The sketch header gives no wiring for this project. See the book.

## Console commands

"run" the main list; "hand" one test to run with the selector in HAND; "auto" the same request with it in AUTO.

## Files

- `config.h`
- `p061-exceptions.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `mbrtu.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p061-exceptions
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p061-exceptions
```
