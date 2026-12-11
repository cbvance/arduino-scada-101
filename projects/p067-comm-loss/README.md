# Project 67: Handle Loss of Communication

From *101 Arduino SCADA Projects*, Part VI, Modbus.

The client of Project 59, made ready for the day a device stops answering. It marks old data as old, stops waiting on a dead device every pass, sends the station a heartbeat, and sends the drive a stop when it no longer knows what the station wants.

**Boards:** Uno R4 WiFi

## Wiring

Devices: address 1 the station (p057-rtu-server), address 2 the drive (p059-drive-sim).

## Console commands

"st" scores; "v" values, with STALE on old ones; "watch <seconds>" set the station's client watch (0 = off); "beat 0" stop sending the heartbeat, "beat 1" send it again; "drst" reset a drive fault.

## Files

- `config.h`
- `p067-comm-loss.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `modbus.h`, `mbrtu.h`, `poller.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R4 WiFi:

```
arduino-cli compile --fqbn arduino:renesas_uno:unor4wifi projects/p067-comm-loss
arduino-cli upload -p COM5 --fqbn arduino:renesas_uno:unor4wifi projects/p067-comm-loss
```
