// p043-pump-state: one pump as a state machine with proof of running.
// 101 Arduino SCADA Projects, Project 43. Board: Uno R3.
// Bench: Part V wiring, I/O list revision E (see station.h).
// Console: "start", "stop", "rst", "st".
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

void control() {                       // 100 ms task
  stationAnalogs();
  bool run = pumpStep(p1, DI[I_P101_RUN].state);
  doWrite(DO[O_P101], run);            // the output follows the state
}

Task tasks[] = {
  {  10, 0, stationInputs },
  { 100, 0, control       },
  {   5, 0, stationAlive  },           // last: proof of life for KH
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "start") == 0) {
    if (p1.state == P_FAULT) Serial.println(F("refused: FAULT"));
    else                     p1.request = true;
    return true;
  }
  if (strcmp(cmd, "stop") == 0) { p1.request = false; return true; }
  if (strcmp(cmd, "rst") == 0)  { pumpReset(p1); return true; }
  if (strcmp(cmd, "st") == 0)   { pumpPrint(p1); return true; }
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
