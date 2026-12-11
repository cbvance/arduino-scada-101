# Project 73: Store and Forward

From *101 Arduino SCADA Projects*, Part VII, Networks and IIoT.

The edge node of Project 72, with a memory. When the broker cannot be reached it keeps each change, with the time it happened, and sends them marked as history when the broker returns.

**Boards:** Uno R4 WiFi

## Wiring

The sketch header gives no wiring for this project. See the book.

## Console commands

"st" shows stored, forwarded, and lost; "tags"; "time"; "link 0" drop the broker and stay away, "link 1" go back.

## Files

- `config.h`
- `p073-store-forward.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `mbrtu.h`, `poller.h`, `net.h`, `secrets.example.h`, `mqtt.h`, `spb.h`, `clock.h`, `edge.h`, `spbnode.h`

## Before the first build

This sketch includes `secrets.h`, which is not in the repository. Copy
`secrets.example.h` to `secrets.h` in this folder and put your own network
name and passwords in it. `tools/compile-all.sh` makes the copy if there
is none.

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p073-store-forward
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p073-store-forward
```
