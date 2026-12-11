// p046-pid-level: a PI controller holds the wet well level by setting
// pump speed. Tested open loop against the signal generator, then
// closed loop against a simulated well.
// 101 Arduino SCADA Projects, Project 46. Board: Uno R3.
// Bench: Part V wiring, plus the 0 to 10 V output of Project 35 on
//   TB1-16 (MCP4725 and LM358). 0 to 100 percent speed is 0 to 10 V.
// Console: "sp <ft>", "auto", "man", "man <percent>", "pv",
//   "sim <0|1>", "qin <gpm>".
#include "config.h"
#include "bench.h"
#include "inputs.h"
#include "outputs.h"
#include "analog.h"
#include "ads1115.h"
#include "loop420.h"
#include "logic.h"
#include "station.h"
#include "aout.h"

AoPoint AO[] = {
  // tag       TB1  units  euLo  euHi   codeLo  codeHi
  { "SC_101",  16,  "%",   0.0,  100.0, 0,      4095 },
};

// kc 8, ti 60 s, no derivative. Direct acting: level up, speed up.
Pid   pid = { 8.0, 60.0, 0.0, false, 0.0, 100.0, false, 0.0, 0.0, 0.0 };
float spFt = 8.0;

// The simulated well: 100 gallons per foot, pump 500 gpm at full speed.
bool  sim      = false;
float simLevel = 10.0;
float simQin   = 200.0;
const float GAL_PER_FT = 100.0, PUMP_GPM = 500.0;

float pvFt   = 0;
bool  pvGood = false;

float pct(float ft) { return ft / 20.0 * 100.0; }

void control() {                       // 100 ms task
  stationAnalogs();
  if (sim) {
    simLevel += (simQin - PUMP_GPM * pid.out / 100.0) / GAL_PER_FT / 60.0 * 0.1;
    if (simLevel < 0.0)  simLevel = 0.0;
    if (simLevel > 20.0) simLevel = 20.0;
    pvFt   = simLevel;
    pvGood = true;
  } else {
    pvFt   = AI[LT].value;
    pvGood = aiGood(LT);
  }
  if (!pvGood && pid.automatic) {      // never control on a bad value
    pid.automatic = false;
    Serial.println(F("PV BAD: MANUAL"));
  }
  pidUpdate(pid, pct(spFt), pct(pvFt), 0.1);
  aoWrite(AO[0], pid.out);
}

Task tasks[] = {
  {  10, 0, stationInputs },
  { 100, 0, control       },
  {   5, 0, stationAlive  },           // last: proof of life for KH
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strncmp(cmd, "sp ", 3) == 0) {
    float v = atof(cmd + 3);
    if (v >= 0.0 && v <= 20.0) spFt = v;
    return true;
  }
  if (strcmp(cmd, "auto") == 0) {
    if (pvGood) pid.automatic = true;
    else        Serial.println(F("refused: PV BAD"));
    return true;
  }
  if (strncmp(cmd, "man", 3) == 0) {
    pid.automatic = false;
    if (cmd[3] == ' ') {
      float v = atof(cmd + 4);
      pid.out = v < 0.0 ? 0.0 : (v > 100.0 ? 100.0 : v);
    }
    return true;
  }
  if (strncmp(cmd, "sim ", 4) == 0) {
    sim = (cmd[4] == '1');
    simLevel = 10.0;
    return true;
  }
  if (strncmp(cmd, "qin ", 4) == 0) { simQin = atof(cmd + 4); return true; }
  if (strcmp(cmd, "pv") == 0) {
    Serial.print(F("LIC_100  sp "));  Serial.print(spFt, 2);
    Serial.print(F("  pv "));         Serial.print(pvFt, 2);
    Serial.print(F(" ft  out "));     Serial.print(pid.out, 1);
    Serial.print(pid.automatic ? F(" %  AUTO") : F(" %  MAN"));
    Serial.println(sim ? F("  SIM") : F(""));
    return true;
  }
  return false;
}

void setup() {
  stationBegin();
  aoWrite(AO[0], 0.0);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
