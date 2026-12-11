// p034-ao-current: a 4-20 mA output, read back through an input.
// 101 Arduino SCADA Projects, Project 34. Board: Uno R3.
// Wiring: MCP4725 VDD 5 V, GND, SDA A4, SCL A5. Its output to the
//   input of the voltage to current module. Module supply from F3.
//   Module current output to TB1-16. For the test, TB1-16 through the
//   meter to TB1-10, which has a 100 ohm shunt read by ADS channel 1.
// Console: "ao <percent>", "code <0..4095>", "pv", "i2c".
#include "config.h"
#include "bench.h"
#include "analog.h"
#include "ads1115.h"
#include "aout.h"

const float   SHUNT_OHMS  = 100.0;
const uint8_t CH_READBACK = 1;
const float   TOLERANCE   = 0.5;       // mA between command and read-back
const uint8_t MISMATCH_N  = 10;        // 100 ms samples: one second

AoPoint AO[] = {
  // tag       TB1  units  euLo  euHi   codeLo  codeHi
  { "FY_300",  16,  "%",   0.0,  100.0, 0,      4095 },
};

float   readmA   = 0;
uint8_t badCount = 0;
bool    mismatch = false;

float commandmA() {                    // what the code should produce
  return 4.0 + 16.0 * AO[0].code / 4095.0;
}

void convert() {                       // 10 ms task
  adsScan();
}

void compare() {                       // 100 ms task
  readmA = adsOk ? adsLoop_mA(CH_READBACK, SHUNT_OHMS) : 0.0;
  float diff = readmA - commandmA();
  if (diff < 0) diff = -diff;
  if (diff <= TOLERANCE) {
    badCount = 0;
    mismatch = false;
  } else if (badCount < MISMATCH_N && ++badCount >= MISMATCH_N) {
    mismatch = true;
  }
}

Task tasks[] = {
  {  10, 0, convert },
  { 100, 0, compare },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strncmp(cmd, "ao ", 3) == 0) {
    if (!aoWrite(AO[0], atof(cmd + 3))) Serial.println(F("MCP4725 no answer"));
    return true;
  }
  if (strncmp(cmd, "code ", 5) == 0) {
    long c = atol(cmd + 5);
    AO[0].code = (uint16_t)(c < 0 ? 0 : (c > 4095 ? 4095 : c));
    if (!dacWrite(AO[0].code)) Serial.println(F("MCP4725 no answer"));
    return true;
  }
  if (strcmp(cmd, "pv") == 0) {
    Serial.print(AO[0].tag);
    Serial.print(F("  cmd "));   Serial.print(commandmA(), 2);
    Serial.print(F(" mA  code "));  Serial.print(AO[0].code);
    Serial.print(F("  read "));  Serial.print(readmA, 2);
    Serial.println(mismatch ? F(" mA  MISMATCH") : F(" mA  OK"));
    return true;
  }
  if (strcmp(cmd, "i2c") == 0) { i2cScan(); return true; }
  return false;
}

void setup() {
  adsBegin();                          // starts Wire for both chips
  aoWrite(AO[0], 0.0);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
