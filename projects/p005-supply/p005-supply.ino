// p005-supply: the controller measures its own 24 V supply.
// 101 Arduino SCADA Projects, Project 5. Board: Uno R3.
// Wiring: +24 V bus - R1 47k - A0 - R2 10k - 0 V common.
#include "config.h"
#include "bench.h"

const uint8_t PIN_HEARTBEAT = LED_BUILTIN;
const uint8_t PIN_BUS_V     = A0;
const float   DIVIDER       = 5.7;       // (47k + 10k) / 10k
const float   BUS_LOW_V     = 21.6;      // 24 V less 10 percent

float busVolts = 0;
bool  busLow   = false;

void readSupply() {                      // 100 ms task
  int   raw = analogRead(PIN_BUS_V);
  float pin = raw * (LOGIC_MV / 1000.0) / ADC_MAX;
  float v   = pin * DIVIDER;
  busVolts += (v - busVolts) * 0.1;      // light smoothing
  busLow    = busVolts < BUS_LOW_V;
}

void heartbeat() {                       // 125 ms task
  static bool on = false;
  on = !on;
  digitalWrite(PIN_HEARTBEAT, on);
}

Task tasks[] = {
  { 100, 0, readSupply },
  { 125, 0, heartbeat  },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "v") == 0) {
    Serial.print(F("bus "));  Serial.print(busVolts, 2);
    Serial.print(F(" V  low="));  Serial.println(busLow);
    return true;
  }
  return false;
}

void setup() {
  pinMode(PIN_HEARTBEAT, OUTPUT);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
