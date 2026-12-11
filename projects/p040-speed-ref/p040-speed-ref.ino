// p040-speed-ref: a run contact and a 0 to 10 V speed reference for a
// variable speed drive. Clamped to a minimum speed and ramped.
// 101 Arduino SCADA Projects, Project 40. Board: Uno R3.
// Wiring: relay module IN1 D8, channel 1 COM and NO as a dry run
//   contact. MCP4725 and LM358 as Project 35: 0 to 10 V on TB1-16.
// Console: "spd <Hz>", "run <0|1>", "pv".
#include "config.h"
#include "bench.h"
#include "outputs.h"
#include "aout.h"

const float MIN_HZ        = 20.0;      // the pump moves no water below this
const float MAX_HZ        = 60.0;
const float RAMP_HZ_PER_S = 5.0;

DoPoint DO[] = {
  // tag          pin  TB1  activeLow  safe
  { "P101_RUN_CMD", 8,  0,   true,      false },
};
const uint8_t DO_N = sizeof(DO) / sizeof(DO[0]);

AoPoint AO[] = {
  // tag       TB1  units  euLo  euHi  codeLo  codeHi    0 to 60 Hz
  { "SC_101",  16,  "Hz",  0.0,  60.0, 0,      4095 },
};

bool  running   = false;
bool  limited   = false;
float requestHz = 0.0;                 // what was asked for
float outHz     = 0.0;                 // what is being sent

void reference() {                     // 100 ms task
  float want = running ? requestHz : 0.0;
  limited = running && want < MIN_HZ;
  if (limited)       want = MIN_HZ;
  if (want > MAX_HZ) want = MAX_HZ;
  float step = RAMP_HZ_PER_S * 0.1;
  if (!running)                 outHz = 0.0;       // stop: no ramp
  else if (outHz < want - step) outHz += step;
  else if (outHz > want + step) outHz -= step;
  else                          outHz = want;
  aoWrite(AO[0], outHz);
}

Task tasks[] = {
  { 100, 0, reference },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strncmp(cmd, "spd ", 4) == 0) {
    float v = atof(cmd + 4);
    requestHz = v < 0.0 ? 0.0 : v;
    return true;
  }
  if (strncmp(cmd, "run ", 4) == 0) {
    running = (cmd[4] == '1');
    doWrite(DO[0], running);           // the contact does not wait
    return true;
  }
  if (strcmp(cmd, "pv") == 0) {
    Serial.print(F("SC_101  req "));  Serial.print(requestHz, 1);
    Serial.print(F("  out "));        Serial.print(outHz, 1);
    Serial.print(F(" Hz"));
    if (limited) Serial.print(F(" LIMITED"));
    Serial.print(F("  run "));        Serial.println(running ? 1 : 0);
    return true;
  }
  return false;
}

void setup() {
  doBegin(DO, DO_N);
  Wire.begin();
  Wire.setClock(400000);
  aoWrite(AO[0], 0.0);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
