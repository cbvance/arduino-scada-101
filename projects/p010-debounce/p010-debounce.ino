// p010-debounce: counts every raw edge and every debounced change, so
// the two can be compared.
// 101 Arduino SCADA Projects, Project 10. Board: Uno R3.
// Wiring: switch between TB1-1 (D2) and TB1-7 (0 V). Internal pull-up.
// Console: "cnt" prints both counts, "clr" zeroes them.
// Self-contained so it reads the same as the book. From Project 11 on,
// debounce comes from inputs.h.
#include "config.h"
#include "bench.h"

const uint8_t PIN_SWITCH = 2;
const uint8_t STABLE     = 3;      // samples that must agree

uint32_t rawEdges   = 0;           // every change seen, every scan
uint32_t cleanEdges = 0;           // debounced changes
bool     rawLast    = false;
bool     state      = false;       // debounced value, true = closed
uint8_t  count      = 0;

void countRaw() {                  // called every scan, not from a task
  bool closed = digitalRead(PIN_SWITCH) == LOW;
  if (closed != rawLast) {
    rawLast = closed;
    rawEdges++;
  }
}

void debounce() {                  // 10 ms task
  bool closed = digitalRead(PIN_SWITCH) == LOW;
  if (closed == state) {
    count = 0;                     // agrees with what we believe
  } else if (++count >= STABLE) {
    state = closed;                // three in a row disagree: accept
    count = 0;
    cleanEdges++;
    Serial.print(millis());
    Serial.println(state ? F("  CLOSED") : F("  OPEN"));
  }
}

Task tasks[] = {
  { 10, 0, debounce },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "cnt") == 0) {
    Serial.print(F("raw "));    Serial.print(rawEdges);
    Serial.print(F("  clean ")); Serial.println(cleanEdges);
    return true;
  }
  if (strcmp(cmd, "clr") == 0) {
    rawEdges = 0;
    cleanEdges = 0;
    Serial.println(F("cleared"));
    return true;
  }
  return false;
}

void setup() {
  pinMode(PIN_SWITCH, INPUT_PULLUP);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  countRaw();
  pollConsole();
  endScan();
}
