// p016-hoa: decodes a three position selector from two contacts and
// reports the combination the switch cannot make as a fault.
// 101 Arduino SCADA Projects, Project 16. Board: Uno R3.
// Wiring: HAND contact TB1-5 (D6), AUTO contact TB1-6 (D7), both to
// 0 V on TB1-7. Internal pull-ups.
#include "config.h"
#include "bench.h"
#include "inputs.h"

DiPoint DI[] = {
  // tag         pin  TB1  activeLow  pullup
  { "HS_100H",   6,   5,   true,      true },
  { "HS_100A",   7,   6,   true,      true },
};
const uint8_t DI_N = sizeof(DI) / sizeof(DI[0]);

enum Mode : uint8_t { MODE_OFF, MODE_HAND, MODE_AUTO, MODE_FAULT };
const char *const MODE_NAME[] = { "OFF", "HAND", "AUTO", "FAULT" };

Mode mode = MODE_OFF;

Mode decode(bool hand, bool automatic) {
  if (hand && automatic) return MODE_FAULT;   // the switch cannot do this
  if (hand)              return MODE_HAND;
  if (automatic)         return MODE_AUTO;
  return MODE_OFF;
}

void scanSelector() {                  // 10 ms task
  diScan(DI, DI_N);
  Mode m = decode(DI[0].state, DI[1].state);
  if (m != mode) {
    mode = m;
    Serial.print(millis());
    Serial.print(F("  HS_100  "));
    Serial.println(MODE_NAME[mode]);
  }
}

Task tasks[] = {
  { 10, 0, scanSelector },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "mode") == 0) {
    Serial.println(MODE_NAME[mode]);
    return true;
  }
  return false;
}

void setup() {
  diBegin(DI, DI_N);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
