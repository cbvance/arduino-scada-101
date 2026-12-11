// p035-ao-volts: a 0 to 10 V output from the MCP4725 and an LM358.
// 101 Arduino SCADA Projects, Project 35. Board: Uno R3.
// Wiring: MCP4725 output to LM358 pin 3. Pin 8 to +24 V (F3), pin 4
//   to GND. 10k from pin 1 to pin 2, 10k from pin 2 to GND: gain 2.
//   Pin 1 to TB1-16.
// Console: "ao <percent>", "pv", "i2c".
#include "config.h"
#include "bench.h"
#include "aout.h"

AoPoint AO[] = {
  // tag       TB1  units  euLo  euHi   codeLo  codeHi
  { "SC_101",  16,  "%",   0.0,  100.0, 0,      4095 },
};

void heartbeat() {                     // 500 ms task
  digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
}

Task tasks[] = {
  { 500, 0, heartbeat },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strncmp(cmd, "ao ", 3) == 0) {
    if (!aoWrite(AO[0], atof(cmd + 3))) Serial.println(F("MCP4725 no answer"));
    return true;
  }
  if (strcmp(cmd, "pv") == 0) {
    Serial.print(AO[0].tag);
    Serial.print(F("  cmd "));    Serial.print(AO[0].value, 1);
    Serial.print(F(" %  code ")); Serial.print(AO[0].code);
    Serial.print(F("  nominal ")); Serial.print(AO[0].code * 10.0 / 4095.0, 2);
    Serial.println(F(" V"));
    return true;
  }
  if (strcmp(cmd, "i2c") == 0) { i2cScan(); return true; }
  return false;
}

void setup() {
  Wire.begin();
  Wire.setClock(400000);
  aoWrite(AO[0], 0.0);
  pinMode(LED_BUILTIN, OUTPUT);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
