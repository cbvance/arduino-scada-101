// p028-filter: one signal through three paths, and two test signals
// that measure what each filter does.
// 101 Arduino SCADA Projects, Project 28. Board: Uno R3.
// Wiring: potentiometer ends to 5 V and TB1-7 (0 V), wiper to A1.
// Paths: raw. First-order filter. Median of three, then first-order.
// Console: "pv" prints all three paths.
//   "tau <seconds>" sets the time constant.
//   "step"  applies 0 to 100 and times 63 and 95 percent.
//   "spike" adds one sample 10 high and prints how far each path moved.
//   "noise" prints peak to peak of raw and filtered over 5 seconds.
#include "config.h"
#include "bench.h"
#include "analog.h"
#include "filters.h"

const uint8_t PIN_LEVEL = A1;
const float   DT        = 0.010;       // the sample task runs every 10 ms

AiPoint AI[] = {
  // tag       TB1  units  inLo  inHi   euLo  euHi
  { "LT_100",  9,   "ft",  0,    1023,  0.0,  20.0 },
};

float tau = 2.0;
Ema   fEma  = { 0, false };            // first-order on the raw signal
Med3  med   = { { 0, 0, 0 }, 0 };
Ema   fBoth = { 0, false };            // first-order on the median
float raw = 0, vEma = 0, vBoth = 0;

enum Test : uint8_t { NONE, STEP, SPIKE, NOISE };
Test     test  = NONE;
uint16_t ticks = 0;
bool     got63 = false;
float    pkRaw = 0, pkEma = 0, pkBoth = 0;      // spike: peak movement
float    rawLo = 0, rawHi = 0, filtLo = 0, filtHi = 0;   // noise window

void runPaths(float x) {
  raw   = x;
  vEma  = emaUpdate(fEma, x, DT, tau);
  vBoth = emaUpdate(fBoth, med3Update(med, x), DT, tau);
}

void resetPaths(float x) {
  fEma.y = x;   fEma.primed = true;
  fBoth.y = x;  fBoth.primed = true;
  med.h[0] = med.h[1] = med.h[2] = x;  med.n = 3;
}

void sample() {                        // 10 ms task
  if (test == STEP) {
    runPaths(100.0);
    ticks++;
    if (!got63 && vEma >= 63.2) {
      got63 = true;
      Serial.print(F("63 pct at "));  Serial.print(ticks * DT, 2);
      Serial.println(F(" s"));
    }
    if (vEma >= 95.0) {
      Serial.print(F("95 pct at "));  Serial.print(ticks * DT, 2);
      Serial.println(F(" s"));
      test = NONE;
      fEma.primed = fBoth.primed = false;   // back to the real signal
      med.n = 0;
    }
    return;
  }
  if (test == SPIKE) {
    runPaths(ticks == 0 ? 20.0 : 10.0);     // one sample, 10 high
    if (raw   - 10.0 > pkRaw)  pkRaw  = raw   - 10.0;
    if (vEma  - 10.0 > pkEma)  pkEma  = vEma  - 10.0;
    if (vBoth - 10.0 > pkBoth) pkBoth = vBoth - 10.0;
    if (++ticks >= 50) {
      Serial.print(F("raw "));    Serial.print(pkRaw, 2);
      Serial.print(F("  ema "));  Serial.print(pkEma, 2);
      Serial.print(F("  med "));  Serial.println(pkBoth, 2);
      test = NONE;
      fEma.primed = fBoth.primed = false;
      med.n = 0;
    }
    return;
  }
  analogRead(PIN_LEVEL);
  aiUpdate(AI[0], analogRead(PIN_LEVEL));
  runPaths(AI[0].value);
  if (test == NOISE) {
    if (ticks == 0) { rawLo = rawHi = raw; filtLo = filtHi = vBoth; }
    if (raw   < rawLo)  rawLo  = raw;
    if (raw   > rawHi)  rawHi  = raw;
    if (vBoth < filtLo) filtLo = vBoth;
    if (vBoth > filtHi) filtHi = vBoth;
    if (++ticks >= 500) {
      Serial.print(F("p-p  raw "));  Serial.print(rawHi - rawLo, 3);
      Serial.print(F("  filt "));    Serial.println(filtHi - filtLo, 3);
      test = NONE;
    }
  }
}

Task tasks[] = {
  { 10, 0, sample },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "pv") == 0) {
    Serial.print(F("raw "));        Serial.print(raw, 2);
    Serial.print(F("  ema "));      Serial.print(vEma, 2);
    Serial.print(F("  med+ema "));  Serial.print(vBoth, 2);
    Serial.println(F(" ft"));
    return true;
  }
  if (strncmp(cmd, "tau ", 4) == 0) {
    float v = atof(cmd + 4);
    if (v >= 0.0 && v <= 60.0) tau = v;
    Serial.print(F("tau s "));  Serial.println(tau, 2);
    return true;
  }
  if (strcmp(cmd, "step") == 0) {
    resetPaths(0.0);  ticks = 0;  got63 = false;  test = STEP;
    return true;
  }
  if (strcmp(cmd, "spike") == 0) {
    resetPaths(10.0);  ticks = 0;  pkRaw = pkEma = pkBoth = 0;  test = SPIKE;
    return true;
  }
  if (strcmp(cmd, "noise") == 0) {
    ticks = 0;  test = NOISE;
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
