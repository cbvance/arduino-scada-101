// p047-pid-temp: a PID controller holds the temperature of a resistor
// by switching it on for part of every two seconds.
// 101 Arduino SCADA Projects, Project 47. Board: Uno R3.
// This project stands alone. The station wiring on D5, D6, and D7
// comes off for it and goes back afterward.
// Wiring: MAX31855 VIN 5 V, GND, CS D5, CLK D6, DO D7 (bit-banged, so
//   the SPI pins stay free). Thermocouple taped to the heater resistor.
//   Heater: 220 ohm 5 W across LOAD+ and LOAD- of switch board
//   channel 1, gate on D9, with a pilot light across it.
//   D12 keeps KH in, as in every Part V sketch.
// The resistor gets hot enough to burn. Do not leave it unattended.
// Console: "sp <deg F>", "auto", "man <percent>", "kc <n>", "ti <s>",
//   "td <s>", "pv", "log".
#include "config.h"
#include "bench.h"
#include "inputs.h"
#include "outputs.h"
#include "logic.h"

const uint8_t PIN_CS = 5, PIN_CLK = 6, PIN_DO = 7;
const uint8_t PIN_HEAT  = 9;
const uint8_t PIN_ALIVE = 12;
const float   SPAN_F    = 250.0;       // 0 to 250 F is 0 to 100 percent
const float   LIMIT_F   = 180.0;       // above this the heater is off
const float   SP_MAX_F  = 150.0;
const uint8_t WINDOW    = 20;          // 100 ms ticks: a 2 second window

// kc 5, ti 120 s, td 0. Reverse acting: temperature down, output up.
Pid   pid = { 5.0, 120.0, 0.0, true, 0.0, 100.0, false, 0.0, 0.0, 0.0 };
float spF   = 120.0;
float tipF  = 0, coldF = 0;
uint8_t fault   = 0;                   // from the MAX31855
bool    overLimit = false;
bool    logging   = false;
uint8_t  tick     = 0;
uint16_t seconds  = 0;
bool     pulse    = false;

uint32_t readWord() {                  // 32 bits, clocked out by hand
  uint32_t v = 0;
  digitalWrite(PIN_CS, LOW);
  for (uint8_t i = 0; i < 32; i++) {
    digitalWrite(PIN_CLK, HIGH);
    v = (v << 1) | (digitalRead(PIN_DO) ? 1UL : 0UL);
    digitalWrite(PIN_CLK, LOW);
  }
  digitalWrite(PIN_CS, HIGH);
  return v;
}

void readTemperature() {
  uint32_t v = readWord();
  fault = v & 0x07;
  float tipC = ((int32_t)v >> 18) * 0.25;
  int16_t cj = (v >> 4) & 0x0FFF;
  if (cj & 0x0800) cj -= 4096;
  coldF = cj * 0.0625 * 1.8 + 32.0;
  if (!fault) tipF = tipC * 1.8 + 32.0;
}

void control() {                       // 100 ms task
  readTemperature();
  overLimit = (tipF >= LIMIT_F);
  if (fault || overLimit) {            // a heater must fail off
    pid.automatic = false;
    pid.out = 0.0;
  }
  pidUpdate(pid, spF / SPAN_F * 100.0, tipF / SPAN_F * 100.0, 0.1);

  // Time proportioning: on for out percent of each window.
  if (++tick >= WINDOW) tick = 0;
  digitalWrite(PIN_HEAT, (tick * 100.0 / WINDOW) < pid.out ? HIGH : LOW);
}

void logLine() {                       // 10 s task
  seconds += 10;
  if (!logging) return;
  Serial.print(seconds);      Serial.print(F(" s  "));
  Serial.print(tipF, 1);      Serial.print(F(" F  out "));
  Serial.println(pid.out, 1);
}

void alive() {                         // 5 ms task
  pulse = !pulse;
  digitalWrite(PIN_ALIVE, pulse);
}

Task tasks[] = {
  {   100, 0, control },
  { 10000, 0, logLine },
  {     5, 0, alive   },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strncmp(cmd, "sp ", 3) == 0) {
    float v = atof(cmd + 3);
    if (v >= 32.0 && v <= SP_MAX_F) spF = v;
    else Serial.println(F("refused: setpoint limit 150 F"));
    return true;
  }
  if (strcmp(cmd, "auto") == 0) {
    if (fault)          Serial.println(F("refused: sensor fault"));
    else if (overLimit) Serial.println(F("refused: over limit"));
    else                pid.automatic = true;
    return true;
  }
  if (strncmp(cmd, "man ", 4) == 0) {
    float v = atof(cmd + 4);
    pid.automatic = false;
    pid.out = v < 0.0 ? 0.0 : (v > 100.0 ? 100.0 : v);
    return true;
  }
  if (strncmp(cmd, "kc ", 3) == 0) { pid.kc = atof(cmd + 3); return true; }
  if (strncmp(cmd, "ti ", 3) == 0) {
    float v = atof(cmd + 3);
    if (v >= 1.0) pid.ti = v;
    return true;
  }
  if (strncmp(cmd, "td ", 3) == 0) { pid.td = atof(cmd + 3); return true; }
  if (strcmp(cmd, "log") == 0) { logging = !logging; seconds = 0; return true; }
  if (strcmp(cmd, "pv") == 0) {
    Serial.print(F("TIC_300  sp "));  Serial.print(spF, 1);
    Serial.print(F("  pv "));         Serial.print(tipF, 1);
    Serial.print(F(" F  cold "));     Serial.print(coldF, 1);
    Serial.print(F(" F  out "));      Serial.print(pid.out, 1);
    Serial.print(pid.automatic ? F(" %  AUTO") : F(" %  MAN"));
    if (fault & 0x01)   Serial.print(F("  BAD OPEN"));
    else if (fault)     Serial.print(F("  BAD SHORT"));
    if (overLimit)      Serial.print(F("  HIGH LIMIT"));
    Serial.println();
    return true;
  }
  return false;
}

void setup() {
  digitalWrite(PIN_HEAT, LOW);         // heater off first
  pinMode(PIN_HEAT, OUTPUT);
  digitalWrite(PIN_CS, HIGH);
  pinMode(PIN_CS, OUTPUT);
  pinMode(PIN_CLK, OUTPUT);
  pinMode(PIN_DO, INPUT);
  pinMode(PIN_ALIVE, OUTPUT);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
