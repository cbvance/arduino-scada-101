// p015-encoder: decodes a quadrature encoder with a state table.
// 101 Arduino SCADA Projects, Project 15. Board: Uno R3.
// Wiring: encoder A to D6, B to D7, common to 0 V. Internal pull-ups.
// Polled every scan. Good for a hand-turned encoder. A motor shaft
// needs interrupts or a counter chip.
// Console: "pos" prints position and errors, "zero" clears both.
#include "config.h"
#include "bench.h"

const uint8_t PIN_A = 6;
const uint8_t PIN_B = 7;

// Index: (previous state << 2) | current state, state = (A << 1) | B.
// +1 and -1 are single steps. 0 is no change or an illegal double step.
const int8_t QDEC[16] = {
   0, -1, +1,  0,
  +1,  0,  0, -1,
  -1,  0,  0, +1,
   0, +1, -1,  0,
};

uint8_t  prevState = 0;
long     position  = 0;
uint16_t errors    = 0;
long     lastShown = 0;

uint8_t readState() {
  return (digitalRead(PIN_A) << 1) | digitalRead(PIN_B);
}

void pollEncoder() {                   // every scan
  uint8_t cur = readState();
  if (cur == prevState) return;
  int8_t step = QDEC[(prevState << 2) | cur];
  if (step == 0) errors++;             // both changed: a step was missed
  else position += step;
  prevState = cur;
}

void showPosition() {                  // 100 ms task
  if (position != lastShown) {
    lastShown = position;
    Serial.print(F("position "));  Serial.println(position);
  }
}

Task tasks[] = {
  { 100, 0, showPosition },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "pos") == 0) {
    Serial.print(F("position "));  Serial.print(position);
    Serial.print(F("  errors "));  Serial.println(errors);
    return true;
  }
  if (strcmp(cmd, "zero") == 0) {
    position = 0;
    errors = 0;
    lastShown = 0;
    Serial.println(F("zeroed"));
    return true;
  }
  return false;
}

void setup() {
  pinMode(PIN_A, INPUT_PULLUP);
  pinMode(PIN_B, INPUT_PULLUP);
  prevState = readState();
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollEncoder();
  pollConsole();
  endScan();
}
