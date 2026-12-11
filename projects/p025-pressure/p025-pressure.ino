// p025-pressure: a ratiometric pressure transducer, read as a percent
// of its own supply.
// 101 Arduino SCADA Projects, Project 25. Board: Uno R3.
// Wiring: transducer red to 5 V, black to TB1-7 (0 V), signal to TB1-10.
//   TB1-10 to A2. 100k from TB1-10 to TB1-7 pulls an open input low.
// Output is 10 percent of supply at 0 psi and 90 percent at 100 psi.
// Console: "pv" prints percent of supply, psi, feet of water, quality.
#include "config.h"
#include "bench.h"
#include "analog.h"

const uint8_t PIN_PRESSURE = A2;
const float   FT_PER_PSI   = 2.31;
const uint8_t STABLE       = 3;        // samples before the state changes

AiPoint AI[] = {
  // tag       TB1  units   inLo  inHi  euLo  euHi    signal is % of supply
  { "PT_100",  10,  "psi",  10.0, 90.0, 0.0,  100.0 },
};

enum State : uint8_t { OK, LOW_FAULT, HIGH_FAULT };
State   state   = LOW_FAULT;           // bad until proven good
State   pending = LOW_FAULT;
uint8_t count   = 0;

void readPressure() {                  // 100 ms task
  analogRead(PIN_PRESSURE);
  int raw = analogRead(PIN_PRESSURE);
  float pct = raw * 100.0 / ADC_MAX;   // percent of supply
  State now;
  if      (pct <  5.0) now = LOW_FAULT;
  else if (pct > 95.0) now = HIGH_FAULT;
  else                 now = OK;
  if (now == state) {
    count = 0;
  } else {
    if (now != pending) { pending = now; count = 0; }
    if (++count >= STABLE) { state = now; count = 0; }
  }
  if (state == OK && now == OK) aiUpdate(AI[0], pct);
  else if (state != OK)         aiHold(AI[0], pct);
}

Task tasks[] = {
  { 100, 0, readPressure },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "pv") == 0) {
    Serial.print(AI[0].tag);
    Serial.print(F("  "));         Serial.print(AI[0].in, 1);
    Serial.print(F(" %Vs  "));     Serial.print(AI[0].value, 1);
    Serial.print(F(" psi  "));     Serial.print(AI[0].value * FT_PER_PSI, 1);
    Serial.print(F(" ft H2O  "));
    if      (state == LOW_FAULT)  Serial.println(F("BAD LOW"));
    else if (state == HIGH_FAULT) Serial.println(F("BAD HIGH"));
    else                          Serial.println(F("GOOD"));
    return true;
  }
  return false;
}

void setup() {
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
