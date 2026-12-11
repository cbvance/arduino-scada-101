// p050-alarms: high and low level alarms that do not chatter.
// 101 Arduino SCADA Projects, Project 50. Board: Uno R3.
// Bench: Part V wiring. The signal generator on LT_100 sets the level.
// Console: "al" lists the alarms, "db <ft>" sets the deadband,
//   "dly <s>" sets the delay, "wob <0|1>" adds a test wobble of half
//   a foot each way, twice a second, "clr" zeroes the counts.
#include "config.h"
#include "bench.h"
#include "inputs.h"
#include "outputs.h"
#include "analog.h"
#include "ads1115.h"
#include "loop420.h"
#include "logic.h"
#include "station.h"

AnaAlarm hi = { "LAH_100", true,  12.0, 0.5, { 3000, 0, false, false }, false, 0 };
AnaAlarm lo = { "LAL_100", false, 2.0,  0.5, { 3000, 0, false, false }, false, 0 };

bool    wobble = false;
uint8_t tick   = 0;
float   level  = 0;

void control() {                       // 100 ms task
  stationAnalogs();
  level = AI[LT].value;
  if (wobble) {                        // 2.5 ticks up, 2.5 ticks down
    tick = (tick + 1) % 5;
    level += (tick < 3) ? 0.5 : -0.5;
  }
  bool good = aiGood(LT);
  bool any  = alarmUpdate(hi, level, good);
  any = alarmUpdate(lo, level, good) || any;
  doWrite(DO[O_ALARM], any || !good);
}

Task tasks[] = {
  {  10, 0, stationInputs },
  { 100, 0, control       },
  {   5, 0, stationAlive  },           // last: proof of life for KH
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

void printAlarm(const AnaAlarm &a) {
  Serial.print(a.name);
  Serial.print(a.active ? F("  ACTIVE  count ") : F("  normal  count "));
  Serial.println(a.count);
}

bool appCommand(char *cmd) {
  if (strcmp(cmd, "al") == 0) {
    Serial.print(F("level "));  Serial.print(level, 2);
    Serial.println(aiGood(LT) ? F(" ft") : F(" ft  LT_100 BAD: level alarms held"));
    printAlarm(hi);
    printAlarm(lo);
    return true;
  }
  if (strncmp(cmd, "db ", 3) == 0) {
    float v = atof(cmd + 3);
    if (v >= 0.0 && v <= 5.0) { hi.deadband = v; lo.deadband = v; }
    return true;
  }
  if (strncmp(cmd, "dly ", 4) == 0) {
    float v = atof(cmd + 4);
    if (v >= 0.0 && v <= 600.0) {
      hi.delay.preset = (uint32_t)(v * 1000.0);
      lo.delay.preset = hi.delay.preset;
    }
    return true;
  }
  if (strncmp(cmd, "wob ", 4) == 0) { wobble = (cmd[4] == '1'); return true; }
  if (strcmp(cmd, "clr") == 0) { hi.count = 0; lo.count = 0; return true; }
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
