// p049-first-out: when several things go wrong together, record which
// went wrong first.
// 101 Arduino SCADA Projects, Project 49. Board: Uno R3.
// Training build. Not a safety function.
// Bench: Part V wiring.
// Console: "start", "stop", "rst", "st", "fo".
#include "config.h"
#include "bench.h"
#include "inputs.h"
#include "outputs.h"
#include "analog.h"
#include "ads1115.h"
#include "loop420.h"
#include "logic.h"
#include "station.h"

Pump p1 = { "P101", P_STOPPED, PF_NONE, false, 0 };
Ton  lowLevel = { 1000, 0, false, false };

// The causes, in priority order. Two that arrive in the same scan are
// recorded in this order, because nothing finer can be known.
enum { C_ES, C_LSL, C_RUN_LOST, C_FAIL_START, C_COUNT };
bool     seen[C_COUNT];
uint8_t  order[C_COUNT];               // causes in the order they arrived
uint32_t at[C_COUNT];                  // when each arrived
uint8_t  arrived = 0;
bool     proven  = false;              // P101 has been seen running
bool     armed   = false;              // P101 is commanded, or tripped

void printCause(uint8_t c) {
  switch (c) {
    case C_ES:         Serial.print(F("ES_100"));             break;
    case C_LSL:        Serial.print(F("LSL_100"));            break;
    case C_RUN_LOST:   Serial.print(F("P101 RUN LOST"));      break;
    case C_FAIL_START: Serial.print(F("P101 FAIL TO START")); break;
  }
}

bool causeActive(uint8_t c) {
  switch (c) {
    case C_ES:         return armed && !DI[I_ES].state;
    case C_LSL:        return armed && lowLevel.q;
    case C_RUN_LOST:   return proven && !DI[I_P101_RUN].state;
    case C_FAIL_START: return p1.fault == PF_FAIL_TO_START;
  }
  return false;
}

void capture() {                       // 10 ms task, after the inputs
  stationInputs();
  for (uint8_t c = 0; c < C_COUNT; c++) {
    if (seen[c] || !causeActive(c)) continue;
    seen[c]        = true;
    order[arrived] = c;
    at[arrived]    = millis();
    arrived++;
  }
}

void control() {                       // 100 ms task
  stationAnalogs();
  tonUpdate(lowLevel, DI[I_LSL].state);
  bool commanded = (p1.state == P_STARTING || p1.state == P_RUNNING);
  if (commanded) armed = true;       // stays true through a trip
  if (p1.state == P_STOPPED || p1.state == P_STOPPING) armed = false;
  if (commanded && (!DI[I_ES].state || lowLevel.q)) pumpTrip(p1);
  doWrite(DO[O_P101], pumpStep(p1, DI[I_P101_RUN].state));
  if (p1.state == P_RUNNING) proven = true;
  if (p1.state == P_STOPPING || p1.state == P_STOPPED) proven = false;
}

Task tasks[] = {
  {  10, 0, capture      },
  { 100, 0, control      },
  {   5, 0, stationAlive },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "start") == 0) {
    if (p1.state == P_FAULT || arrived > 0) Serial.println(F("refused: reset first"));
    else                                    p1.request = true;
    return true;
  }
  if (strcmp(cmd, "stop") == 0) { p1.request = false; return true; }
  if (strcmp(cmd, "st") == 0)   { pumpPrint(p1); return true; }
  if (strcmp(cmd, "fo") == 0) {
    if (arrived == 0) { Serial.println(F("no trips")); return true; }
    Serial.print(F("FIRST OUT: "));  printCause(order[0]);  Serial.println();
    for (uint8_t i = 1; i < arrived; i++) {
      Serial.print(i + 1);  Serial.print(F(": "));  printCause(order[i]);
      Serial.print(F("  +"));  Serial.print(at[i] - at[0]);
      Serial.println(F(" ms"));
    }
    return true;
  }
  if (strcmp(cmd, "rst") == 0) {
    pumpReset(p1);
    arrived = 0;
    proven  = false;
    armed   = false;
    for (uint8_t c = 0; c < C_COUNT; c++) seen[c] = false;
    return true;
  }
  return false;
}

void setup() {
  stationBegin();
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
