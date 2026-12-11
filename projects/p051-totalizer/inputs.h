// inputs.h - debounced discrete inputs for 101 Arduino SCADA Projects.
// Introduced in Project 10. Include after bench.h.
// tools/sync-bench.sh copies this file into every project that uses it.
#ifndef INPUTS_H
#define INPUTS_H
#include <Arduino.h>

struct DiPoint {
  const char *tag;
  uint8_t     pin;
  uint8_t     tb;          // TB1 terminal number
  bool        activeLow;   // true: a LOW pin means the point is TRUE
  bool        pullup;      // true: use the internal pull-up
  bool        state;       // debounced value
  uint8_t     count;       // samples in a row that disagree with state
  bool        changed;     // set when state changes, cleared by diReport
  uint32_t    changes;     // total debounced changes since power up
};

const uint8_t DI_STABLE = 3;   // samples that must agree: 30 ms at 10 ms

inline void diBegin(DiPoint *p, uint8_t n) {
  for (uint8_t i = 0; i < n; i++) {
    pinMode(p[i].pin, p[i].pullup ? INPUT_PULLUP : INPUT);
  }
}

// Call from a 10 ms task.
inline void diScan(DiPoint *p, uint8_t n) {
  for (uint8_t i = 0; i < n; i++) {
    bool raw = digitalRead(p[i].pin) == (p[i].activeLow ? LOW : HIGH);
    if (raw == p[i].state) {
      p[i].count = 0;                    // agrees: start over
    } else if (++p[i].count >= DI_STABLE) {
      p[i].state   = raw;                // disagreed three times: accept
      p[i].count   = 0;
      p[i].changed = true;
      p[i].changes++;
    }
  }
}

// Print every point that changed since the last call.
inline void diReport(DiPoint *p, uint8_t n) {
  for (uint8_t i = 0; i < n; i++) {
    if (!p[i].changed) continue;
    p[i].changed = false;
    Serial.print(millis());
    Serial.print(F("  TB1-"));  Serial.print(p[i].tb);
    Serial.print(F("  "));      Serial.print(p[i].tag);
    Serial.println(p[i].state ? F("  TRUE") : F("  FALSE"));
  }
}

// Print the whole list.
inline void diList(DiPoint *p, uint8_t n) {
  for (uint8_t i = 0; i < n; i++) {
    Serial.print(F("TB1-"));  Serial.print(p[i].tb);
    Serial.print(F("  D"));   Serial.print(p[i].pin);
    Serial.print(F("  "));    Serial.print(p[i].tag);
    Serial.println(p[i].state ? F("  TRUE") : F("  FALSE"));
  }
}

#endif
