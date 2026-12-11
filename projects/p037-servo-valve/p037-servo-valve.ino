// p037-servo-valve: a hobby servo as a control valve actuator, with a
// rate limit. The pulse is made by Timer 1, not by the program.
// 101 Arduino SCADA Projects, Project 37. Board: Uno R3 (or Nano).
// The timer registers belong to the ATmega328P. No Servo library.
// Wiring: servo supply to the 5 V bus, ground to GND, signal to D9.
//   100 uF across the servo supply at the servo.
// Console: "pos <percent>", "rate <percent per second>", "pv".
#include "config.h"
#include "bench.h"

float command = 0.0;                   // where the valve is asked to be
float sent    = 0.0;                   // where it has been told to be
float rate    = 10.0;                  // percent per second

void servoBegin() {
  pinMode(9, OUTPUT);
  ICR1   = 39999;                      // 20 ms period at 0.5 us a count
  OCR1A  = 2000;                       // 1.0 ms: closed
  TCCR1A = _BV(COM1A1) | _BV(WGM11);
  TCCR1B = _BV(WGM13) | _BV(WGM12) | _BV(CS11);
}

void servoWrite(float pct) {           // 0 to 100 percent
  OCR1A = 2000 + (uint16_t)(pct * 20.0);     // 1.0 to 2.0 ms
}

void position() {                      // 20 ms task: one pulse period
  float step = rate * 0.020;
  if      (sent < command - step) sent += step;
  else if (sent > command + step) sent -= step;
  else                            sent = command;
  servoWrite(sent);
}

Task tasks[] = {
  { 20, 0, position },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strncmp(cmd, "pos ", 4) == 0) {
    float v = atof(cmd + 4);
    command = v < 0.0 ? 0.0 : (v > 100.0 ? 100.0 : v);
    return true;
  }
  if (strncmp(cmd, "rate ", 5) == 0) {
    float v = atof(cmd + 5);
    if (v >= 1.0 && v <= 500.0) rate = v;
    Serial.print(F("rate %/s "));  Serial.println(rate, 0);
    return true;
  }
  if (strcmp(cmd, "pv") == 0) {
    Serial.print(F("FV_100  cmd "));  Serial.print(command, 1);
    Serial.print(F("  sent "));       Serial.println(sent, 1);
    return true;
  }
  return false;
}

void setup() {
  servoBegin();
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
