// p017-estop: monitors a hardwired emergency stop chain, latches the
// trip, and refuses to run until the chain is healthy AND reset.
// 101 Arduino SCADA Projects, Project 17. Board: Uno R3.
// The chain itself removes output power. This sketch only watches.
// Wiring: F4 load side - E-stop (NC) - door switch (NC) - output power
//         terminal. A Project 11 input from that terminal to D5.
//         Stand-in output on D8.
// Console: "run 1", "run 0", "rst", "st".
// Training build. Not a safety function.
#include "config.h"
#include "bench.h"
#include "inputs.h"

const uint8_t PIN_RUN_OUT = 8;         // stand-in for a pump start

DiPoint DI[] = {
  // tag        pin  TB1  activeLow  pullup
  { "ES_100",   5,   4,   true,      true },   // TRUE = chain healthy
};
const uint8_t DI_N = sizeof(DI) / sizeof(DI[0]);

bool tripped    = true;                // power up tripped: prove it first
bool runRequest = false;

void status() {
  Serial.print(F("chain "));     Serial.print(DI[0].state ? F("HEALTHY") : F("OPEN"));
  Serial.print(F("  tripped ")); Serial.print(tripped);
  Serial.print(F("  request ")); Serial.print(runRequest);
  Serial.print(F("  output "));  Serial.println(digitalRead(PIN_RUN_OUT));
}

void scanChain() {                     // 10 ms task
  diScan(DI, DI_N);
  if (DI[0].changed) {
    DI[0].changed = false;
    Serial.print(millis());
    Serial.println(DI[0].state ? F("  ES_100  HEALTHY") : F("  ES_100  OPEN"));
  }
  if (!DI[0].state && !tripped) {
    tripped    = true;                 // latch
    runRequest = false;                // a trip cancels the request
    Serial.println(F("TRIP latched"));
  }
  digitalWrite(PIN_RUN_OUT, (runRequest && !tripped) ? HIGH : LOW);
}

Task tasks[] = {
  { 10, 0, scanChain },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "run 1") == 0) {
    if (tripped) Serial.println(F("refused: tripped"));
    else runRequest = true;
    return true;
  }
  if (strcmp(cmd, "run 0") == 0) { runRequest = false; return true; }
  if (strcmp(cmd, "rst") == 0) {
    if (DI[0].state) { tripped = false; Serial.println(F("reset")); }
    else Serial.println(F("refused: chain open"));
    return true;
  }
  if (strcmp(cmd, "st") == 0) { status(); return true; }
  return false;
}

void setup() {
  pinMode(PIN_RUN_OUT, OUTPUT);
  digitalWrite(PIN_RUN_OUT, LOW);
  diBegin(DI, DI_N);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
