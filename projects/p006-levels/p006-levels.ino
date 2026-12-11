// p006-levels: measures a resistor divider and a MOSFET level shifter
// before any 3.3 V part is connected.
// 101 Arduino SCADA Projects, Project 6. Board: Uno R3.
// Wiring: D8 - R1 1k - A0 - R2 2k - GND.
//         D9 - shifter HV1, shifter LV1 - A1, HV = 5V, LV = 3.3V.
#include "config.h"
#include "bench.h"

const uint8_t PIN_DRIVE_DIV   = 8;    // 5 V output into the divider
const uint8_t PIN_DRIVE_SHIFT = 9;    // 5 V output into the shifter
const uint8_t PIN_SENSE_DIV   = A0;   // divider midpoint
const uint8_t PIN_SENSE_SHIFT = A1;   // shifter low-voltage side

void levelTest() {                    // 1 s task
  static bool state = false;
  state = !state;
  digitalWrite(PIN_DRIVE_DIV, state);
  digitalWrite(PIN_DRIVE_SHIFT, state);
  delayMicroseconds(200);             // let the lines settle
  Serial.print(state ? F("HIGH ") : F("LOW  "));
  Serial.print(F("divider "));
  Serial.print(toMillivolts(analogRead(PIN_SENSE_DIV)));
  Serial.print(F(" mV  shifter "));
  Serial.print(toMillivolts(analogRead(PIN_SENSE_SHIFT)));
  Serial.println(F(" mV"));
}

Task tasks[] = {
  { 1000, 0, levelTest },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

void setup() {
  pinMode(PIN_DRIVE_DIV, OUTPUT);
  pinMode(PIN_DRIVE_SHIFT, OUTPUT);
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
