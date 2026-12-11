// p021-ads1115: both loops through the ADS1115, and a 4.096 V reference
// read by the ADS1115 and by the Uno for comparison.
// 101 Arduino SCADA Projects, Project 21. Board: Uno R3.
// Wiring: ADS1115 VDD 5 V, GND, SDA A4, SCL A5, ADDR GND.
//   TB1-9  (LT_100): 100 ohm shunt to TB1-7, 10k to ADS channel 0.
//   TB1-10 (FT_100): 100 ohm shunt to TB1-7, 10k to ADS channel 1.
//   LM4040 4.096 V output to ADS channel 3 and to Uno pin A2.
// Console: "pv" prints both loops, "ref" prints the reference both ways.
#include "config.h"
#include "bench.h"
#include "analog.h"
#include "ads1115.h"

const float   SHUNT_OHMS  = 100.0;
const uint8_t CH_LT = 0, CH_FT = 1, CH_REF = 3;
const uint8_t PIN_REF_UNO = A2;
enum { LT, FT };

AiPoint AI[] = {
  // tag       TB1  units   inLo  inHi  euLo  euHi     signal is mA
  { "LT_100",  9,   "ft",   4.0,  20.0, 0.0,  20.0  },
  { "FT_100",  10,  "gpm",  4.0,  20.0, 0.0,  500.0 },
};

void convert() {                       // 10 ms task
  adsScan();
}

void update() {                        // 100 ms task
  if (!adsOk) { aiHold(AI[LT], 0); aiHold(AI[FT], 0); return; }
  aiUpdate(AI[LT], adsLoop_mA(CH_LT, SHUNT_OHMS));
  aiUpdate(AI[FT], adsLoop_mA(CH_FT, SHUNT_OHMS));
}

Task tasks[] = {
  {  10, 0, convert },
  { 100, 0, update  },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "pv") == 0) {
    if (!adsOk) { Serial.println(F("ADS1115 no answer")); return true; }
    aiPrint(AI[LT], 2, 1);
    aiPrint(AI[FT], 2, 0);
    return true;
  }
  if (strcmp(cmd, "ref") == 0) {
    if (!adsOk) { Serial.println(F("ADS1115 no answer")); return true; }
    analogRead(PIN_REF_UNO);
    int raw = analogRead(PIN_REF_UNO);
    Serial.print(F("ref  ADS "));   Serial.print(adsVolts(CH_REF), 4);
    Serial.print(F(" V  Uno "));    Serial.print(toMillivolts(raw) / 1000.0, 3);
    Serial.println(F(" V"));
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
