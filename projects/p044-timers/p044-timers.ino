// p044-timers: an on-delay, an off-delay, and a restart lockout.
// 101 Arduino SCADA Projects, Project 44. Board: Uno R3.
// Bench: Part V wiring. The LSL_100 switch on TB1-4 is the test input:
//   open it and, three seconds later, the alarm output comes on.
//   "run 1" turns on P101_START and P102_START together. "run 0" drops
//   P101_START at once and P102_START five seconds later, standing in
//   for a seal water valve that stays open after the pump stops.
//   A stopped pump cannot be restarted for ten seconds.
// Console: "run <0|1>", "t".
#include "config.h"
#include "bench.h"
#include "inputs.h"
#include "outputs.h"
#include "analog.h"
#include "ads1115.h"
#include "loop420.h"
#include "logic.h"
#include "station.h"

const uint32_t RESTART_MS = 10000;

Ton alarmDelay = { 3000, 0, false, false };
Tof sealWater  = { 5000, 0, false, false };
bool     running   = false;
bool     everRan   = false;
uint32_t stoppedAt = 0;

void control() {                       // 100 ms task
  stationAnalogs();
  doWrite(DO[O_ALARM], tonUpdate(alarmDelay, DI[I_LSL].state));
  doWrite(DO[O_P101], running);
  doWrite(DO[O_P102], tofUpdate(sealWater, running));
}

Task tasks[] = {
  {  10, 0, stationInputs },
  { 100, 0, control       },
  {   5, 0, stationAlive  },           // last: proof of life for KH
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "run 1") == 0) {
    uint32_t idle = millis() - stoppedAt;
    if (everRan && !running && idle < RESTART_MS) {
      Serial.print(F("refused: restart in "));
      Serial.print((RESTART_MS - idle + 999) / 1000);
      Serial.println(F(" s"));
    } else {
      running = true;
      everRan = true;
    }
    return true;
  }
  if (strcmp(cmd, "run 0") == 0) {
    if (running) stoppedAt = millis();
    running = false;
    return true;
  }
  if (strcmp(cmd, "t") == 0) {
    Serial.print(F("on-delay timing "));   Serial.print(alarmDelay.timing);
    Serial.print(F(" q "));                Serial.print(alarmDelay.q);
    Serial.print(F("   off-delay timing "));  Serial.print(sealWater.timing);
    Serial.print(F(" q "));                Serial.println(sealWater.q);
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
