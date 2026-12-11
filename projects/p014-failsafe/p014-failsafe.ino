// p014-failsafe: the same alarm wired two ways, to show which one
// survives a broken wire.
// 101 Arduino SCADA Projects, Project 14. Board: Uno R3.
// LSH_100, TB1-3, D4: normally closed float, opens on high level.
//   Circuit open = pin HIGH = alarm TRUE. A broken wire is an alarm.
// LSH_100X, TB1-4, D5: normally open float, closes on high level.
//   Circuit closed = pin LOW = alarm TRUE. A broken wire is silence.
#include "config.h"
#include "bench.h"
#include "inputs.h"

DiPoint DI[] = {
  // tag          pin  TB1  activeLow  pullup
  { "LSH_100",    4,   3,   false,     true },   // fail-safe
  { "LSH_100X",   5,   4,   true,      true },   // not fail-safe
};
const uint8_t DI_N = sizeof(DI) / sizeof(DI[0]);

void scanInputs() {                    // 10 ms task
  diScan(DI, DI_N);
  diReport(DI, DI_N);
}

Task tasks[] = {
  { 10, 0, scanInputs },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "io") == 0) { diList(DI, DI_N); return true; }
  return false;
}

void setup() {
  diBegin(DI, DI_N);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
