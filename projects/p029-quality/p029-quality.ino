// p029-quality: every analog value carries a quality, and a bad value
// is held, not shown.
// 101 Arduino SCADA Projects, Project 29. Board: Uno R3.
// Wiring: as Project 21. Generator on the LT_100 loop at TB1-9.
// Console: "pv" prints milliamps, feet, and quality as word and code.
#include "config.h"
#include "bench.h"
#include "analog.h"
#include "ads1115.h"
#include "loop420.h"

const float   SHUNT_OHMS = 100.0;
const uint8_t CH_LT = 0;

AiPoint AI[] = {
  // tag       TB1  units  inLo  inHi  euLo  euHi     signal is mA
  { "LT_100",  9,   "ft",  4.0,  20.0, 0.0,  20.0 },
};

LoopMon mon = { LOOP_COMM, LOOP_COMM, 0 };     // bad until proven good

void convert() {                       // 10 ms task
  adsScan();
}

void update() {                        // 100 ms task
  float mA = adsOk ? adsLoop_mA(CH_LT, SHUNT_OHMS) : 0.0;
  LoopState now = loopCheck(mA, adsOk);
  LoopState s   = loopDebounce(mon, now);
  uint8_t   q   = loopQuality(s);
  // Take a new value only when both the believed state and this very
  // sample are usable. Otherwise keep the last one.
  if (q != Q_BAD && loopQuality(now) != Q_BAD) aiUpdate(AI[0], mA, q);
  else if (q == Q_BAD)                         aiHold(AI[0], mA);
}

Task tasks[] = {
  {  10, 0, convert },
  { 100, 0, update  },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "pv") == 0) {
    Serial.print(AI[0].tag);
    Serial.print(F("  "));       Serial.print(AI[0].in, 2);
    Serial.print(F(" mA  "));    Serial.print(AI[0].value, 1);
    Serial.print(F(" ft  "));    loopPrint(mon.state);
    Serial.println();
    return true;
  }
  return false;
}

void setup() {
  adsBegin();
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
