# Project 9: Read a Dry Contact

From *101 Arduino SCADA Projects*, Part II, Discrete Inputs.

One contact, an external pull-up, and the contact type that turns a pin level into a meaning.

**Boards:** Uno R3

## Wiring

5V - R1 4.7k - node. Node - R2 1k - D4. Node - TB1-3. Contact between TB1-3 and TB1-7 (0 V).

## Console commands

"no" sets normally open, "nc" sets normally closed.

## Files

- `config.h`
- `p009-dry-contact.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p009-dry-contact
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p009-dry-contact
```
