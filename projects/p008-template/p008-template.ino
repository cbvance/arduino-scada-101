// p008-template: the starting point for every later project.
// Banner, console, scan scheduler, heartbeat. Copy this folder,
// rename it, change FW_NAME in config.h, and add tasks.
// 101 Arduino SCADA Projects, Project 8.
#include "config.h"
#include "bench.h"

#ifndef LED_BUILTIN
  #define LED_BUILTIN 2   // ESP32: the core names no LED pin
#endif
const uint8_t PIN_HEARTBEAT = LED_BUILTIN;

void heartbeat() {                     // 125 ms task
  static bool on = false;
  on = !on;
  digitalWrite(PIN_HEARTBEAT, on);
}

void report() {                        // 1 s task
  // Nothing printed by default. Type "scan" at the console.
}

Task tasks[] = {
  {  125, 0, heartbeat },
  { 1000, 0, report    },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

void setup() {
  pinMode(PIN_HEARTBEAT, OUTPUT);
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);     // the Project 4 scheduler
  pollConsole();               // the Project 3 console
  endScan();
}
