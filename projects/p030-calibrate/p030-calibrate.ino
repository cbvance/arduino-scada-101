// p030-calibrate: a two point calibration of the LT_100 loop, stored
// in EEPROM.
// 101 Arduino SCADA Projects, Project 30. Board: Uno R3.
// Wiring: as Project 29. The meter in series is the standard.
// corrected mA = uncorrected mA x gain + offset
// Console: "pv" prints corrected milliamps, feet, and quality.
//   "cal"     prints gain and offset.
//   "cal lo"  with 4.000 mA applied.
//   "cal hi"  with 20.000 mA applied. Solves and stores.
//   "cal clr" returns to gain 1, offset 0.
#include "config.h"
#include "bench.h"
#include "analog.h"
#include "ads1115.h"
#include "filters.h"
#include "loop420.h"
#include <EEPROM.h>

const float    SHUNT_OHMS = 100.0;
const uint8_t  CH_LT      = 0;
const uint16_t CAL_MAGIC  = 0xCA11;    // marks a stored calibration
const int      CAL_ADDR   = 0;

struct Cal {
  uint16_t magic;
  float    gain;
  float    offset;
};
Cal cal = { CAL_MAGIC, 1.0, 0.0 };

AiPoint AI[] = {
  // tag       TB1  units  inLo  inHi  euLo  euHi     signal is mA
  { "LT_100",  9,   "ft",  4.0,  20.0, 0.0,  20.0 },
};

LoopMon mon    = { LOOP_COMM, LOOP_COMM, 0 };
Ema     smooth = { 0, false };         // steadies the reading for capture
float   rawmA  = 0;                    // uncorrected, smoothed
float   capLo  = 0;
bool    haveLo = false;

bool solveCal(float rawLo, float rawHi, Cal &c) {
  if (rawHi - rawLo < 8.0) return false;        // points too close
  float gain   = (20.0 - 4.0) / (rawHi - rawLo);
  float offset = 4.0 - rawLo * gain;
  if (gain < 0.95 || gain > 1.05) return false; // not a trim: a fault
  if (offset < -0.5 || offset > 0.5) return false;
  c.gain = gain;  c.offset = offset;
  return true;
}

void printCal() {
  Serial.print(F("gain "));      Serial.print(cal.gain, 4);
  Serial.print(F("  offset "));  Serial.println(cal.offset, 3);
}

void convert() {                       // 10 ms task
  adsScan();
}

void update() {                        // 100 ms task
  float mA = adsOk ? adsLoop_mA(CH_LT, SHUNT_OHMS) : 0.0;
  rawmA = emaUpdate(smooth, mA, 0.1, 0.5);
  float corrected = mA * cal.gain + cal.offset;
  LoopState now = loopCheck(corrected, adsOk);
  LoopState s   = loopDebounce(mon, now);
  uint8_t   q   = loopQuality(s);
  if (q != Q_BAD && loopQuality(now) != Q_BAD) aiUpdate(AI[0], corrected, q);
  else if (q == Q_BAD)                         aiHold(AI[0], corrected);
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
  if (strcmp(cmd, "cal") == 0) { printCal(); return true; }
  if (strcmp(cmd, "cal lo") == 0) {
    capLo  = rawmA;
    haveLo = true;
    Serial.print(F("lo captured "));  Serial.println(capLo, 3);
    return true;
  }
  if (strcmp(cmd, "cal hi") == 0) {
    if (haveLo && solveCal(capLo, rawmA, cal)) {
      cal.magic = CAL_MAGIC;
      EEPROM.put(CAL_ADDR, cal);
      Serial.print(F("cal stored  "));
      printCal();
    } else {
      Serial.println(F("cal rejected"));
    }
    haveLo = false;
    return true;
  }
  if (strcmp(cmd, "cal clr") == 0) {
    cal.magic = CAL_MAGIC;  cal.gain = 1.0;  cal.offset = 0.0;
    EEPROM.put(CAL_ADDR, cal);
    printCal();
    return true;
  }
  return false;
}

void setup() {
  adsBegin();
  Cal stored;
  EEPROM.get(CAL_ADDR, stored);
  if (stored.magic == CAL_MAGIC) cal = stored;  // else keep gain 1, offset 0
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
