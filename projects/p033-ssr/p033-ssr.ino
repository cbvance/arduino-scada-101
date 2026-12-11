// p033-ssr: a DC solid state relay, and fifty operations in ten seconds.
// 101 Arduino SCADA Projects, Project 33. Board: Uno R3.
// Wiring: SSR control + to D10, control - to GND.
//   SSR load + to the output power terminal, load - to the pilot light,
//   light to TB1-7.
// Console: "out XA_100 <0|1>", "outs", "cyc" runs 50 on-off cycles.
#include "config.h"
#include "bench.h"
#include "outputs.h"

DoPoint DO[] = {
  // tag        pin  TB1  activeLow  safe
  { "XA_100",   10,  15,  false,     false },
};
const uint8_t DO_N = sizeof(DO) / sizeof(DO[0]);

uint8_t cyclesLeft = 0;

void cycle() {                         // 100 ms task
  if (cyclesLeft == 0) return;
  doWrite(DO[0], !DO[0].state);
  if (!DO[0].state) cyclesLeft--;      // count each full on and off
}

Task tasks[] = {
  { 100, 0, cycle },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "cyc") == 0) { cyclesLeft = 50; return true; }
  return doCommand(cmd, DO, DO_N);
}

void setup() {
  doBegin(DO, DO_N);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
