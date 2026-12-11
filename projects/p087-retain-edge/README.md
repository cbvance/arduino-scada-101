# Project 87: Retain Setpoints Through a Power Loss (the edge node)

From *101 Arduino SCADA Projects*, Part VIII, Local HMI and Data.

The edge node of Project 75, which now remembers two numbers through a power loss: its Sparkplug bdSeq, so that a death certificate can never be matched to the wrong birth, and a count of how many times it has started.

**Boards:** Uno R4 WiFi

## Wiring

as Project 75. Nothing is added.

## Console commands

"st"; "tags"; "time"; "rtc set"; "link 0", "link 1"; "keep" shows the kept record.

## Files

- `config.h`
- `p087-retain-edge.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `mbrtu.h`, `poller.h`, `net.h`, `secrets.example.h`, `mqtt.h`, `spb.h`, `clock.h`, `edge.h`, `spbnode.h`, `ds3231.h`, `retain.h`

## Before the first build

This sketch includes `secrets.h`, which is not in the repository. Copy
`secrets.example.h` to `secrets.h` in this folder and put your own network
name and passwords in it. `tools/compile-all.sh` makes the copy if there
is none.

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p087-retain-edge
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p087-retain-edge
```
