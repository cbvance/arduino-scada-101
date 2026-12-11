// p026-ultrasonic: tank level from the echo time of a JSN-SR04T.
// 101 Arduino SCADA Projects, Project 26. Board: Uno R3.
// Wiring: sensor board 5V, GND, Trig to D8, Echo to D3.
// The echo is timed by an interrupt on both edges, so the scan never
// waits for sound. The middle of the last five readings is used.
// Console: "pv" prints distance, level, quality.
//   "h <inches>" sets the mounting height above the tank bottom.
//   "temp <deg F>" sets the air temperature.
#include "config.h"
#include "bench.h"
#include "analog.h"

const uint8_t PIN_TRIG = 8;
const uint8_t PIN_ECHO = 3;
const float   NEAR_IN  = 10.0;         // blind zone
const float   FAR_IN   = 240.0;        // beyond this is not an echo
const uint8_t MISS_MAX = 20;           // 2 seconds of 100 ms cycles

float mountIn = 60.0;                  // sensor face above tank bottom
float airF    = 68.0;

AiPoint AI[] = {
  // tag       TB1  units  inLo  inHi  euLo  euHi    signal is inches down
  { "LT_200",  0,   "ft",  60.0, 0.0,  0.0,  5.0 },
};

volatile uint32_t echoStart = 0, echoWidth = 0;
volatile bool     echoNew   = false;

float   last5[5];
uint8_t have   = 0;                    // readings in last5
uint8_t misses = MISS_MAX;             // cycles since a usable echo

void onEcho() {                        // both edges of the echo pin
  if (digitalRead(PIN_ECHO)) echoStart = micros();
  else { echoWidth = micros() - echoStart; echoNew = true; }
}

float inchesFrom(uint32_t us, float degF) {
  float degC = (degF - 32.0) / 1.8;
  float inPerUs = (331.3 + 0.606 * degC) * 39.37e-6;
  return us * inPerUs / 2.0;           // there and back
}

float median5() {
  float s[5];
  for (uint8_t i = 0; i < 5; i++) s[i] = last5[i];
  for (uint8_t i = 1; i < 5; i++) {    // insertion sort
    float v = s[i];
    int8_t j = i - 1;
    while (j >= 0 && s[j] > v) { s[j + 1] = s[j]; j--; }
    s[j + 1] = v;
  }
  return s[2];
}

void setHeight(float inches) {
  mountIn     = inches;
  AI[0].inLo  = inches;                // surface at the bottom: level 0
  AI[0].euHi  = inches / 12.0;         // surface at the sensor face
}

void ping() {                          // 100 ms task
  noInterrupts();
  bool     fresh = echoNew;
  uint32_t us    = echoWidth;
  echoNew = false;
  interrupts();

  bool usable = false;
  if (fresh) {
    float d = inchesFrom(us, airF);
    if (d >= NEAR_IN && d <= FAR_IN) {
      for (uint8_t i = 4; i > 0; i--) last5[i] = last5[i - 1];
      last5[0] = d;
      if (have < 5) have++;
      usable = true;
    }
  }
  if (usable) {
    misses = 0;
    if (have == 5) aiUpdate(AI[0], median5());
  } else if (misses < MISS_MAX) {
    misses++;
  } else {
    have = 0;                          // start the median again
    aiHold(AI[0], AI[0].in);
  }

  digitalWrite(PIN_TRIG, HIGH);        // start the next measurement
  delayMicroseconds(20);
  digitalWrite(PIN_TRIG, LOW);
}

Task tasks[] = {
  { 100, 0, ping },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "pv") == 0) {
    Serial.print(AI[0].tag);
    Serial.print(F("  "));       Serial.print(AI[0].in, 1);
    Serial.print(F(" in  "));    Serial.print(AI[0].value, 2);
    Serial.print(F(" ft  "));
    if (AI[0].quality == Q_GOOD) Serial.println(F("GOOD"));
    else                         Serial.println(F("BAD NO ECHO"));
    return true;
  }
  if (strncmp(cmd, "h ", 2) == 0) {
    float v = atof(cmd + 2);
    if (v >= 12.0 && v <= FAR_IN) setHeight(v);
    Serial.print(F("height in "));  Serial.println(mountIn, 1);
    return true;
  }
  if (strncmp(cmd, "temp ", 5) == 0) {
    float v = atof(cmd + 5);
    if (v >= -40.0 && v <= 160.0) airF = v;
    Serial.print(F("air F "));  Serial.println(airF, 0);
    return true;
  }
  return false;
}

void setup() {
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_ECHO), onEcho, CHANGE);
  setHeight(mountIn);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
