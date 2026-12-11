// p052-runtime: run time and starts for a pump, counted from the
// proof of running and kept through a power loss.
// 101 Arduino SCADA Projects, Project 52. Board: Uno R3.
// Bench: Part V wiring.
// Console: "start", "stop", "rst", "st", "clr".
// The record is written to EEPROM each time the pump stops. Project 87
// covers retained data properly; address 16 is used here so that the
// calibration from Project 30 at address 0 is left alone.
#include "config.h"
#include "bench.h"
#include "inputs.h"
#include "outputs.h"
#include "analog.h"
#include "ads1115.h"
#include "loop420.h"
#include "logic.h"
#include "station.h"
#include <EEPROM.h>

const uint16_t REC_MAGIC      = 0x52A7;
const int      REC_ADDR       = 16;
const uint8_t  STARTS_LIMIT   = 6;         // starts in any one hour
const uint32_t HOUR_MS        = 3600000UL;

struct Record {
  uint16_t magic;
  uint32_t runSeconds;
  uint32_t starts;
};
Record rec = { REC_MAGIC, 0, 0 };

Pump p1 = { "P101", P_STOPPED, PF_NONE, false, 0 };
bool     wasRunning = false;
uint8_t  tenths     = 0;
uint32_t recent[STARTS_LIMIT + 1];         // times of the latest starts
uint8_t  recentN    = 0;
bool     tooMany    = false;

void noteStart() {
  rec.starts++;
  for (uint8_t i = STARTS_LIMIT; i > 0; i--) recent[i] = recent[i - 1];
  recent[0] = millis();
  if (recentN <= STARTS_LIMIT) recentN++;
  // Too many if the start before the last six was less than an hour ago.
  tooMany = (recentN > STARTS_LIMIT) && (millis() - recent[STARTS_LIMIT] < HOUR_MS);
}

void control() {                       // 100 ms task
  stationAnalogs();
  doWrite(DO[O_P101], pumpStep(p1, DI[I_P101_RUN].state));

  bool running = DI[I_P101_RUN].state;     // the proof, not the command
  if (running && !wasRunning) noteStart();
  if (running && ++tenths >= 10) { tenths = 0; rec.runSeconds++; }
  if (!running && wasRunning) EEPROM.put(REC_ADDR, rec);   // save on stop
  wasRunning = running;
  doWrite(DO[O_ALARM], tooMany);
}

Task tasks[] = {
  {  10, 0, stationInputs },
  { 100, 0, control       },
  {   5, 0, stationAlive  },           // last: proof of life for KH
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "start") == 0) {
    if (p1.state == P_FAULT) Serial.println(F("refused: FAULT"));
    else                     p1.request = true;
    return true;
  }
  if (strcmp(cmd, "stop") == 0) { p1.request = false; return true; }
  if (strcmp(cmd, "rst") == 0)  { pumpReset(p1); tooMany = false; return true; }
  if (strcmp(cmd, "st") == 0) {
    pumpPrint(p1);
    Serial.print(F("run "));       Serial.print(rec.runSeconds / 3600);
    Serial.print(F(" h "));        Serial.print((rec.runSeconds / 60) % 60);
    Serial.print(F(" min "));      Serial.print(rec.runSeconds % 60);
    Serial.print(F(" s   starts "));  Serial.print(rec.starts);
    Serial.println(tooMany ? F("   ALARM STARTS PER HOUR") : F(""));
    return true;
  }
  if (strcmp(cmd, "clr") == 0) {
    rec.runSeconds = 0;
    rec.starts     = 0;
    recentN        = 0;
    tooMany        = false;
    EEPROM.put(REC_ADDR, rec);
    return true;
  }
  return false;
}

void setup() {
  stationBegin();
  Record stored;
  EEPROM.get(REC_ADDR, stored);
  if (stored.magic == REC_MAGIC) rec = stored;
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
