// p007-io-check: reports every discrete input change by tag and
// terminal number. A point to point checkout tool.
// 101 Arduino SCADA Projects, Project 7. Board: Uno R3.
// Inputs are dry contacts from TB1-1..6 to 0 V on TB1-7.
// No debounce yet. That is Project 10.
#include "config.h"
#include "bench.h"
#include "io.h"

void setupInputs() {
  for (uint8_t i = 0; i < DI_COUNT; i++) {
    pinMode(DI[i].pin, INPUT_PULLUP);
  }
}

void readInputs() {                    // 10 ms task
  for (uint8_t i = 0; i < DI_COUNT; i++) {
    bool now = digitalRead(DI[i].pin) == LOW;   // closed = true
    if (now != DI[i].state) {
      DI[i].state = now;
      Serial.print(millis());
      Serial.print(F("  TB1-"));  Serial.print(DI[i].tb);
      Serial.print(F("  "));      Serial.print(DI[i].tag);
      Serial.println(now ? F("  CLOSED") : F("  OPEN"));
    }
  }
}

Task tasks[] = {
  { 10, 0, readInputs },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "io") == 0) {        // print the whole list
    for (uint8_t i = 0; i < DI_COUNT; i++) {
      Serial.print(F("TB1-"));  Serial.print(DI[i].tb);
      Serial.print(F("  D"));   Serial.print(DI[i].pin);
      Serial.print(F("  "));    Serial.print(DI[i].tag);
      Serial.println(DI[i].state ? F("  CLOSED") : F("  OPEN"));
    }
    return true;
  }
  return false;
}

void setup() {
  setupInputs();
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
