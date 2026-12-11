// p032-mosfet: a low-side MOSFET switch with pulse width modulation.
// 101 Arduino SCADA Projects, Project 32. Board: Uno R3.
// Wiring: D9 - 220 ohm - gate. 10k gate to source. Source to 0 V.
//   Drain to LOAD-. LOAD+ to the output power terminal.
//   1N4007 from LOAD- to LOAD+, band at LOAD+.
// Console: "pwm <0..100>" sets the duty in percent.
#include "config.h"
#include "bench.h"

const uint8_t PIN_GATE = 9;            // a PWM pin
uint8_t duty = 0;

void setDuty(uint8_t pct) {
  if (pct > 100) pct = 100;
  duty = pct;
  analogWrite(PIN_GATE, (uint16_t)pct * 255 / 100);
}

void heartbeat() {                     // 500 ms task
  digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
}

Task tasks[] = {
  { 500, 0, heartbeat },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strncmp(cmd, "pwm ", 4) == 0) {
    int v = atoi(cmd + 4);
    setDuty(v < 0 ? 0 : (uint8_t)(v > 100 ? 100 : v));
    Serial.print(F("duty % "));  Serial.println(duty);
    return true;
  }
  return false;
}

void setup() {
  digitalWrite(PIN_GATE, LOW);         // off first
  pinMode(PIN_GATE, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
