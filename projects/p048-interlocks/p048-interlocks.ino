// p048-interlocks: permissives decide whether a pump may start,
// interlocks stop it while it runs, and the controller can say which.
// 101 Arduino SCADA Projects, Project 48. Board: Uno R3.
// Training build. Not a safety function.
// Bench: Part V wiring.
// Console: "start", "stop", "rst", "st", "why".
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
Ton  lowLevel = { 1000, 0, false, false };     // LSL must be low for 1 s
const char *tripCause = "";

// Permissives: every one must be true before P101 may start.
enum { PM_AUTO, PM_NO_FAULT, PM_LEVEL, PM_POWER, PM_COUNT };
bool permissive[PM_COUNT];

void printPermissive(uint8_t i) {
  switch (i) {
    case PM_AUTO:     Serial.print(F("HS_100 not in AUTO"));    break;
    case PM_NO_FAULT: Serial.print(F("trip not reset"));        break;
    case PM_LEVEL:    Serial.print(F("LSL_100 low level"));     break;
    case PM_POWER:    Serial.print(F("ES_100 no output power")); break;
  }
}

bool ready() {
  permissive[PM_AUTO]     = (stationMode() == MODE_AUTO);
  permissive[PM_NO_FAULT] = (p1.state != P_FAULT);
  permissive[PM_LEVEL]    = !DI[I_LSL].state;
  permissive[PM_POWER]    = DI[I_ES].state;
  for (uint8_t i = 0; i < PM_COUNT; i++) if (!permissive[i]) return false;
  return true;
}

void why() {
  if (ready()) { Serial.println(F("P101 ready")); return; }
  Serial.print(F("P101 not ready:"));
  for (uint8_t i = 0; i < PM_COUNT; i++) {
    if (permissive[i]) continue;
    Serial.print(F("  "));
    printPermissive(i);
  }
  Serial.println();
}

void control() {                       // 100 ms task
  stationAnalogs();

  // Interlocks: checked every scan while the pump is commanded.
  bool commanded = (p1.state == P_STARTING || p1.state == P_RUNNING);
  bool low = tonUpdate(lowLevel, DI[I_LSL].state);
  if (commanded && !DI[I_ES].state) { tripCause = "ES_100";  pumpTrip(p1); }
  else if (commanded && low)        { tripCause = "LSL_100"; pumpTrip(p1); }

  // The selector out of AUTO is an ordinary stop, not a trip.
  if (stationMode() != MODE_AUTO) p1.request = false;

  doWrite(DO[O_P101], pumpStep(p1, DI[I_P101_RUN].state));
}

Task tasks[] = {
  {  10, 0, stationInputs },
  { 100, 0, control       },
  {   5, 0, stationAlive  },           // last: proof of life for KH
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "start") == 0) {
    if (ready()) p1.request = true;
    else         why();
    return true;
  }
  if (strcmp(cmd, "stop") == 0) { p1.request = false; return true; }
  if (strcmp(cmd, "rst") == 0)  { pumpReset(p1); tripCause = ""; return true; }
  if (strcmp(cmd, "why") == 0)  { why(); return true; }
  if (strcmp(cmd, "st") == 0) {
    pumpPrint(p1);
    if (p1.fault == PF_TRIP) { Serial.print(F("cause "));  Serial.println(tripCause); }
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
