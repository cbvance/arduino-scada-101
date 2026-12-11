// p027-load-cell: weight from a load cell through an HX711.
// 101 Arduino SCADA Projects, Project 27. Board: Uno R3.
// Wiring: load cell red E+, black E-, white A-, green A+.
//   Module VCC and VDD 5 V, GND, DAT to D4, CLK to D8.
// No library. The chip pulls DAT low when a conversion is ready,
// about ten times a second; the sketch reads only then.
// Console: "pv" prints raw counts and weight.
//   "tare" takes the present reading as zero.
//   "span <kg>" says what weight is on the platform now.
// Zero and span are lost at power off. Project 87 keeps settings.
#include "config.h"
#include "bench.h"
#include "analog.h"

const uint8_t  PIN_DAT   = 4;
const uint8_t  PIN_CLK   = 8;
const uint16_t STALE_MAX = 150;        // 10 ms cycles: 1.5 seconds

int32_t  raw     = 0;
int32_t  zero    = 0;
float    perKg   = 100000.0;           // counts per kg, until "span"
uint16_t stale   = STALE_MAX;          // cycles since the last reading

AiPoint AI[] = {
  // tag       TB1  units  inLo  inHi  euLo  euHi     signal is kg
  { "WT_300",  0,   "kg",  0.0,  5.0,  0.0,  5.0 },
};

int32_t readHX711() {
  uint32_t v = 0;
  noInterrupts();                      // a long clock pulse sleeps the chip
  for (uint8_t i = 0; i < 24; i++) {
    digitalWrite(PIN_CLK, HIGH);
    v = (v << 1) | (digitalRead(PIN_DAT) ? 1UL : 0UL);
    digitalWrite(PIN_CLK, LOW);
  }
  digitalWrite(PIN_CLK, HIGH);         // 25th pulse: gain 128 next time
  digitalWrite(PIN_CLK, LOW);
  interrupts();
  if (v & 0x800000UL) v |= 0xFF000000UL;   // extend the sign
  return (int32_t)v;
}

void weigh() {                         // 10 ms task
  if (digitalRead(PIN_DAT) == LOW) {   // a conversion is ready
    raw   = readHX711();
    stale = 0;
    aiUpdate(AI[0], (raw - zero) / perKg);
  } else if (stale < STALE_MAX) {
    stale++;
  } else {
    aiHold(AI[0], AI[0].in);
  }
}

Task tasks[] = {
  { 10, 0, weigh },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "pv") == 0) {
    Serial.print(AI[0].tag);
    Serial.print(F("  raw "));   Serial.print(raw);
    Serial.print(F("  "));       Serial.print(AI[0].value, 3);
    Serial.print(F(" kg  "));
    if (AI[0].quality == Q_GOOD) Serial.println(F("GOOD"));
    else                         Serial.println(F("BAD NO DATA"));
    return true;
  }
  if (strcmp(cmd, "tare") == 0) {
    zero = raw;
    Serial.println(F("zero taken"));
    return true;
  }
  if (strncmp(cmd, "span ", 5) == 0) {
    float kg = atof(cmd + 5);
    if (kg > 0.0 && raw != zero) {
      perKg = (raw - zero) / kg;
      Serial.print(F("counts per kg "));  Serial.println(perKg, 0);
    } else {
      Serial.println(F("usage: span <kg on the platform>"));
    }
    return true;
  }
  return false;
}

void setup() {
  pinMode(PIN_CLK, OUTPUT);
  digitalWrite(PIN_CLK, LOW);
  pinMode(PIN_DAT, INPUT_PULLUP);      // an open wire reads "not ready"
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
