// p013-pulse-count: counts pulses two ways at once, by interrupt and
// by polling, and turns the interrupt count into a rate and a total.
// 101 Arduino SCADA Projects, Project 13. Board: Uno R3.
// Wiring: pulse source to D2 (INT0). For the test, jumper D9 to D2.
// Console: "gen <hz>" starts the test generator on D9 (31 to 5000),
//          "gen 0" stops it, "flow" prints the numbers, "clr" zeroes.
#include "config.h"
#include "bench.h"

const uint8_t PIN_PULSE = 2;           // FQ_100, must be D2 or D3
const uint8_t PIN_GEN   = 9;           // test generator output
const float   K_PULSES_PER_LITER = 450.0;   // from the sensor data sheet

volatile uint32_t isrCount = 0;        // written only by the interrupt

void onPulse() {                       // runs on every falling edge
  isrCount++;
}

uint32_t polledCount  = 0;             // what a 10 ms poll manages to see
bool     polledLast   = HIGH;
uint32_t lastCount    = 0;
uint32_t pulsesPerSec = 0;
float    litersPerMin = 0;
float    totalLiters  = 0;

void pollPulse() {                     // 10 ms task
  bool level = digitalRead(PIN_PULSE);
  if (polledLast == HIGH && level == LOW) polledCount++;
  polledLast = level;
}

void flowTask() {                      // 1 s task
  noInterrupts();                      // take a clean copy
  uint32_t c = isrCount;
  interrupts();
  pulsesPerSec = c - lastCount;
  lastCount    = c;
  litersPerMin = pulsesPerSec * 60.0 / K_PULSES_PER_LITER;
  totalLiters  = c / K_PULSES_PER_LITER;
}

Task tasks[] = {
  {   10, 0, pollPulse },
  { 1000, 0, flowTask  },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strncmp(cmd, "gen ", 4) == 0) {
    int hz = 0;
    if (sscanf(cmd + 4, "%d", &hz) == 1 && hz >= 31 && hz <= 5000) {
      tone(PIN_GEN, hz);
      Serial.print(F("generator "));  Serial.print(hz);
      Serial.println(F(" Hz"));
    } else {
      noTone(PIN_GEN);
      digitalWrite(PIN_GEN, HIGH);
      Serial.println(F("generator off"));
    }
    return true;
  }
  if (strcmp(cmd, "flow") == 0) {
    noInterrupts();
    uint32_t c = isrCount;
    interrupts();
    Serial.print(F("interrupt "));   Serial.print(c);
    Serial.print(F("  polled "));    Serial.print(polledCount);
    Serial.print(F("  pps "));       Serial.print(pulsesPerSec);
    Serial.print(F("  L/min "));     Serial.print(litersPerMin, 2);
    Serial.print(F("  total L "));   Serial.println(totalLiters, 3);
    return true;
  }
  if (strcmp(cmd, "clr") == 0) {
    noInterrupts();
    isrCount = 0;
    interrupts();
    polledCount = 0;
    lastCount   = 0;
    Serial.println(F("cleared"));
    return true;
  }
  return false;
}

void setup() {
  pinMode(PIN_PULSE, INPUT_PULLUP);
  pinMode(PIN_GEN, OUTPUT);
  digitalWrite(PIN_GEN, HIGH);
  attachInterrupt(digitalPinToInterrupt(PIN_PULSE), onPulse, FALLING);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
