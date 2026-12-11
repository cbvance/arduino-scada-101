// p020-loop-shunt: a 4-20 mA loop read as the voltage across a shunt.
// 101 Arduino SCADA Projects, Project 20. Board: Uno R3.
// Wiring: F3 (+24 V) - generator - TB1-9. Shunt 250 ohm, 0.1 percent,
//         from TB1-9 to TB1-7 (0 V). TB1-9 - 10k - A1. 0.1 uF A1 to GND.
// Console: "pv" prints milliamps, percent of span, and feet.
// The reference is the 5 V rail, taken as exactly LOGIC_MV. It is not,
// which is why the limits in FAT-020 are wide. See Project 21.
#include "config.h"
#include "bench.h"
#include "analog.h"

const uint8_t PIN_LEVEL  = A1;
const float   SHUNT_OHMS = 250.0;

AiPoint AI[] = {
  // tag       TB1  units  inLo  inHi  euLo  euHi     signal is mA
  { "LT_100",  9,   "ft",  4.0,  20.0, 0.0,  20.0 },
};

float readLoop_mA(uint8_t pin) {
  analogRead(pin);                          // settle, discard
  float volts = analogRead(pin) * (LOGIC_MV / 1000.0) / ADC_MAX;
  return volts / SHUNT_OHMS * 1000.0;
}

void readLevel() {                          // 100 ms task
  aiUpdate(AI[0], readLoop_mA(PIN_LEVEL));
}

Task tasks[] = {
  { 100, 0, readLevel },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "pv") == 0) {
    float pct = (AI[0].in - 4.0) / 16.0 * 100.0;
    Serial.print(AI[0].tag);
    Serial.print(F("  "));       Serial.print(AI[0].in, 2);
    Serial.print(F(" mA  "));    Serial.print(pct, 1);
    Serial.print(F(" %  "));     Serial.print(AI[0].value, 1);
    Serial.print(' ');           Serial.println(AI[0].units);
    return true;
  }
  return false;
}

void setup() {
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
