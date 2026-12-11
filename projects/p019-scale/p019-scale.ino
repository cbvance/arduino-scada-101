// p019-scale: read a voltage, scale it to feet from a point table.
// 101 Arduino SCADA Projects, Project 19. Board: Uno R3.
// Wiring: potentiometer ends to 5 V and TB1-7 (0 V), wiper to TB1-9.
//         TB1-9 is wired to A1.
// Console: "pv" prints raw count, volts, and the scaled value.
#include "config.h"
#include "bench.h"
#include "analog.h"

const uint8_t PIN_LEVEL = A1;

AiPoint AI[] = {
  // tag       TB1  units  inLo  inHi   euLo  euHi
  { "LT_100",  9,   "ft",  0,    1023,  0.0,  20.0 },
};

int raw = 0;

void readLevel() {                     // 100 ms task
  analogRead(PIN_LEVEL);               // let the sampling capacitor settle
  raw = analogRead(PIN_LEVEL);
  aiUpdate(AI[0], raw);
}

Task tasks[] = {
  { 100, 0, readLevel },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "pv") == 0) {
    Serial.print(AI[0].tag);
    Serial.print(F("  raw "));   Serial.print(raw);
    Serial.print(F("  "));       Serial.print(toMillivolts(raw) / 1000.0, 3);
    Serial.print(F(" V  "));     Serial.print(AI[0].value, 2);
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
