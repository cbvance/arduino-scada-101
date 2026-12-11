// p036-solenoid: a 24 VDC solenoid valve on the MOSFET switch board.
// 101 Arduino SCADA Projects, Project 36. Board: Uno R3.
// Wiring: switch board channel 1, gate on D9 (Project 32). Valve coil
//   between LOAD+ and LOAD-. The 1N4007 across the load terminals,
//   band at LOAD+, must be fitted.
// XV_101 is normally closed: energize to open. Safe state is closed.
// Console: "out XV_101 <0|1>", "outs".
#include "config.h"
#include "bench.h"
#include "outputs.h"

DoPoint DO[] = {
  // tag        pin  TB1  activeLow  safe
  { "XV_101",   9,   0,   false,     false },
};
const uint8_t DO_N = sizeof(DO) / sizeof(DO[0]);

void heartbeat() {                     // 500 ms task
  digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
}

Task tasks[] = {
  { 500, 0, heartbeat },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  return doCommand(cmd, DO, DO_N);
}

void setup() {
  doBegin(DO, DO_N);
  pinMode(LED_BUILTIN, OUTPUT);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
