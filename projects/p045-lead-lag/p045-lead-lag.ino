// p045-lead-lag: two pumps share the duty and take turns as lead.
// 101 Arduino SCADA Projects, Project 45. Board: Uno R3.
// Bench: Part V wiring. The signal generator on LT_100 sets the level.
//   Lead starts at 8.0 ft, lag at 10.0 ft, both stop at 4.0 ft.
// Console: "st", "rst".
#include "config.h"
#include "bench.h"
#include "inputs.h"
#include "outputs.h"
#include "analog.h"
#include "ads1115.h"
#include "loop420.h"
#include "logic.h"
#include "station.h"
Pump pump[2] = {
  { "P101", P_STOPPED, PF_NONE, false, 0 },
  { "P102", P_STOPPED, PF_NONE, false, 0 },
};

Duty duty = {
  8.0, 10.0, 4.0,                      // start lead, start lag, stop all
  0, false, false,
  { 2000, 0, false, false },           // lead must be called for 2 s
  { 5000, 0, false, false },           // lag must be called for 5 s
  { false, false },
};

void control() {                       // 100 ms task
  stationAnalogs();
  if (aiGood(LT)) {                    // Project 54 decides what a bad level does
    dutyStep(duty, AI[LT].value, pump[0].state != P_FAULT, pump[1].state != P_FAULT);
  }
  pump[0].request = duty.want[0];
  pump[1].request = duty.want[1];
  doWrite(DO[O_P101], pumpStep(pump[0], DI[I_P101_RUN].state));
  doWrite(DO[O_P102], pumpStep(pump[1], DI[I_P102_RUN].state));
}

Task tasks[] = {
  {  10, 0, stationInputs },
  { 100, 0, control       },
  {   5, 0, stationAlive  },           // last: proof of life for KH
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "st") == 0) {
    stationPrintLevel();
    Serial.print(F("lead P10"));  Serial.println(duty.lead + 1);
    pumpPrint(pump[0]);
    pumpPrint(pump[1]);
    return true;
  }
  if (strcmp(cmd, "rst") == 0) { pumpReset(pump[0]); pumpReset(pump[1]); return true; }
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
