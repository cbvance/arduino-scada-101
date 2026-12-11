// p054-fail-safe: what the station does when it cannot trust its own
// level measurement, and an alarm output that reports a dead
// controller.
// 101 Arduino SCADA Projects, Project 54. Board: Uno R3.
// Training build. Not a safety function.
// Bench: Part V wiring, with the alarm circuit changed: the light
//   moves from the NO contact of K3 to the NC contact, K3 COM is fed
//   from F4 directly, and a normally closed contact of KH is wired in
//   parallel. K3 is held in while the station is healthy. The light
//   comes on when K3 drops or when KH drops.
// Normal control: lead and lag on LT_100, as Project 45.
// Float backup, while LT_100 is bad: both pumps start when the high
//   float LSH_100 opens and stop when the low float LSL_100 opens.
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

Ton  lowLevel  = { 1000, 0, false, false };
Ton  goodAgain = { 10000, 0, false, false };   // level good for 10 s
Ton  stagger   = { 5000, 0, false, false };    // second pump 5 s later
bool backup    = true;                 // start in backup until proven
bool backupRun = false;

void control() {                       // 100 ms task
  stationAnalogs();
  bool low   = tonUpdate(lowLevel, DI[I_LSL].state);
  bool high  = DI[I_LSH].state;
  bool avail0 = pump[0].state != P_FAULT, avail1 = pump[1].state != P_FAULT;

  // Which control is in charge.
  bool wasBackup = backup;
  if (!aiGood(LT))                            backup = true;
  else if (tonUpdate(goodAgain, aiGood(LT)))  backup = false;
  if (!aiGood(LT)) tonUpdate(goodAgain, false);
  if (backup != wasBackup) {
    Serial.println(backup ? F("LT_100 BAD: FLOAT BACKUP") : F("LT_100 GOOD: NORMAL CONTROL"));
    backupRun = false;
  }

  if (backup) {
    if (high) backupRun = true;        // the float says the well is full
    if (low)  backupRun = false;       // the float says it is empty
    bool second = tonUpdate(stagger, backupRun);
    pump[0].request = backupRun && avail0;
    pump[1].request = backupRun && avail1 && (second || !avail0);
  } else {
    tonUpdate(stagger, false);
    dutyStep(duty, AI[LT].value, avail0, avail1);
    pump[0].request = duty.want[0];
    pump[1].request = duty.want[1];
  }

  // The low float stops a running pump in either kind of control.
  for (uint8_t i = 0; i < 2; i++) {
    bool commanded = (pump[i].state == P_STARTING || pump[i].state == P_RUNNING);
    if (commanded && low && !backup) pumpTrip(pump[i]);
  }

  doWrite(DO[O_P101], pumpStep(pump[0], DI[I_P101_RUN].state));
  doWrite(DO[O_P102], pumpStep(pump[1], DI[I_P102_RUN].state));

  // K3 is energized only while nothing is wrong.
  bool healthy = !backup && !high && avail0 && avail1;
  doWrite(DO[O_ALARM], healthy);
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
    Serial.println(backup ? F("control FLOAT BACKUP") : F("control NORMAL"));
    Serial.print(F("XA_100 "));
    Serial.println(DO[O_ALARM].state ? F("healthy") : F("ALARM"));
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
