// p011-opto-input: a 24 V field signal read through an optocoupler.
// 101 Arduino SCADA Projects, Project 11. Board: Uno R3.
// Field side: TB1-3 - R1 4.7k - PC817 pin 1. PC817 pin 2 - TB1-7.
//             R2 560 ohm and a reversed 1N4148 across pins 1 and 2.
// Logic side: PC817 pin 4 - D4 (internal pull-up). Pin 3 - GND.
// 24 V present turns the transistor on and pulls D4 LOW.
#include "config.h"
#include "bench.h"
#include "inputs.h"

DiPoint DI[] = {
  // tag        pin  TB1  activeLow  pullup
  { "LSH_100",  4,   3,   true,      true },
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
