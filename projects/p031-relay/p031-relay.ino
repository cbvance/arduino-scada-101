// p031-relay: three relay outputs from a point table.
// 101 Arduino SCADA Projects, Project 31. Board: Uno R3.
// Wiring: relay module VCC 5 V, GND, IN1 D8, IN2 D9, IN3 D10.
//   The module is active low. COM on each channel to the output power
//   terminal. NO to TB1-13, TB1-14, TB1-15.
// Console: "out <tag> <0|1>", "outs".
#include "config.h"
#include "bench.h"
#include "outputs.h"

DoPoint DO[] = {
  // tag            pin  TB1  activeLow  safe
  { "P101_START",   8,   13,  true,      false },
  { "P102_START",   9,   14,  true,      false },
  { "XA_100",       10,  15,  true,      false },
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
  doBegin(DO, DO_N);                   // before anything else
  pinMode(LED_BUILTIN, OUTPUT);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
