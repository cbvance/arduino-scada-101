# Project 27: Weigh with a Load Cell and the HX711

From *101 Arduino SCADA Projects*, Part III, Analog Inputs.

Weight from a load cell through an HX711.

**Boards:** Uno R3

## Wiring

load cell red E+, black E-, white A-, green A+. Module VCC and VDD 5 V, GND, DAT to D4, CLK to D8. No library. The chip pulls DAT low when a conversion is ready, about ten times a second; the sketch reads only then.

## Console commands

"pv" prints raw counts and weight. "tare" takes the present reading as zero. "span <kg>" says what weight is on the platform now. Zero and span are lost at power off. Project 87 keeps settings.

## Files

- `config.h`
- `p027-load-cell.ino`
- Copied from `lib/Bench` by `tools/sync-bench.sh`: `bench.h`, `analog.h`

## Compile and upload

Run from the root of the repository. Change COM5 to the port of your board.

Uno R3:

```
arduino-cli compile --fqbn arduino:avr:uno projects/p027-load-cell
arduino-cli upload -p COM5 --fqbn arduino:avr:uno projects/p027-load-cell
```
