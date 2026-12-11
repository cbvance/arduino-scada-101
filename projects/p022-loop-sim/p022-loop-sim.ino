// p022-loop-sim: reads the loop driven by the LM317 simulator and
// measures how steady it is.
// 101 Arduino SCADA Projects, Project 22. Board: Uno R3.
// Simulator: LM317 IN to loop +. OUT - 56 ohm - 500 ohm trimmer - ADJ.
//   ADJ to loop -. Current = 1.25 V / (56 + trimmer).
// Wiring: F3 (+24 V) to loop +. Loop - to TB1-10. ADS1115 as Project 21.
// Console: "pv" prints both loops. "st" watches FT_100 for one minute
//   and prints the lowest, the highest, and the difference.
#include "config.h"
#include "bench.h"
#include "analog.h"
#include "ads1115.h"

const float   SHUNT_OHMS = 100.0;
const uint8_t CH_LT = 0, CH_FT = 1;
enum { LT, FT };

AiPoint AI[] = {
  // tag       TB1  units   inLo  inHi  euLo  euHi     signal is mA
  { "LT_100",  9,   "ft",   4.0,  20.0, 0.0,  20.0  },
  { "FT_100",  10,  "gpm",  4.0,  20.0, 0.0,  500.0 },
};

bool     watching   = false;
uint32_t watchStart = 0;
float    lo = 0, hi = 0;

void convert() {                       // 10 ms task
  adsScan();
}

void update() {                        // 100 ms task
  if (!adsOk) { aiHold(AI[LT], 0); aiHold(AI[FT], 0); return; }
  aiUpdate(AI[LT], adsLoop_mA(CH_LT, SHUNT_OHMS));
  aiUpdate(AI[FT], adsLoop_mA(CH_FT, SHUNT_OHMS));
}

void watch() {                         // 100 ms task
  float mA = AI[FT].in;
  if (!watching) return;
  if (mA < lo) lo = mA;
  if (mA > hi) hi = mA;
  if (millis() - watchStart >= 60000UL) {
    watching = false;
    Serial.print(F("60 s  min "));  Serial.print(lo, 3);
    Serial.print(F("  max "));      Serial.print(hi, 3);
    Serial.print(F("  span "));     Serial.println(hi - lo, 3);
  }
}

Task tasks[] = {
  {  10, 0, convert },
  { 100, 0, update  },
  { 100, 0, watch   },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "pv") == 0) {
    if (!adsOk) { Serial.println(F("ADS1115 no answer")); return true; }
    aiPrint(AI[LT], 2, 1);
    aiPrint(AI[FT], 2, 0);
    return true;
  }
  if (strcmp(cmd, "st") == 0) {
    lo = hi = AI[FT].in;
    watchStart = millis();
    watching = true;
    Serial.println(F("watching FT_100 for 60 s"));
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
