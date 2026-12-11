# Project 2: Choose the Board and Make It Identify Itself

From *101 Arduino SCADA Projects*, Part I, The Bench.

Reports the board, logic voltage, and clock.

**Boards:** Uno R3, Uno R4 WiFi, Nano, ESP32

## Wiring

The sketch header gives no wiring for this project. See the book.

## Console commands

This sketch adds no console commands.

## Files

- `board.h`
- `p002-board-id.ino`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p002-board-id
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p002-board-id
```

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p002-board-id
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p002-board-id
```

Nano:

```
arduino-cli compile --fqbn arduino:avr:nano projects/p002-board-id
arduino-cli upload -p COM5 --fqbn arduino:avr:nano projects/p002-board-id
```

ESP32:

```
arduino-cli compile --fqbn esp32:esp32:esp32 projects/p002-board-id
arduino-cli upload -p COM5 --fqbn esp32:esp32:esp32 projects/p002-board-id
```
