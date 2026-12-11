// p012-prox: one PNP and one NPN proximity sensor, each through its
// own Project 11 input circuit.
// 101 Arduino SCADA Projects, Project 12. Board: Uno R3.
// PNP: black wire to IN+ of channel 1 (TB1-5), IN- to 0 V.
// NPN: +24 V to IN+ of channel 2, black wire to IN- (TB1-6).
// Both channels pull their pin LOW when the sensor sees metal.
#include "config.h"
#include "bench.h"
#include "inputs.h"

DiPoint DI[] = {
  // tag       pin  TB1  activeLow  pullup
  { "ZS_PNP",  6,   5,   true,      true },
  { "ZS_NPN",  7,   6,   true,      true },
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
