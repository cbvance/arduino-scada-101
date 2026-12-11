// loop420.h - health of a 4-20 mA signal, to NAMUR NE 43.
// Introduced in Project 29. Include after analog.h.
//   0 to 3.6 mA      failure (or a broken wire)      BAD
//   3.6 to 3.8 mA    neither failure nor measurement  UNCERTAIN
//   3.8 to 20.5 mA   measurement                      GOOD
//   20.5 to 21.0 mA  neither                          UNCERTAIN
//   21.0 mA and up   failure                          BAD
#ifndef LOOP420_H
#define LOOP420_H
#include <Arduino.h>

enum LoopState : uint8_t { LOOP_OK, LOOP_EDGE, LOOP_LOW, LOOP_HIGH, LOOP_COMM };

inline LoopState loopCheck(float mA, bool converterOk) {
  if (!converterOk) return LOOP_COMM;
  if (mA <= 3.6)    return LOOP_LOW;       // failure, or broken wire
  if (mA >= 21.0)   return LOOP_HIGH;      // failure
  if (mA < 3.8 || mA > 20.5) return LOOP_EDGE;   // neither
  return LOOP_OK;
}

// A new state must be seen three times in a row before it is believed.
struct LoopMon {
  LoopState state;
  LoopState pending;
  uint8_t   count;
};

inline LoopState loopDebounce(LoopMon &m, LoopState now) {
  if (now == m.state) {
    m.count = 0;
  } else {
    if (now != m.pending) { m.pending = now; m.count = 0; }
    if (++m.count >= 3)   { m.state = now;   m.count = 0; }
  }
  return m.state;
}

inline uint8_t loopQuality(LoopState s) {
  if (s == LOOP_OK)   return 192;          // Q_GOOD
  if (s == LOOP_EDGE) return 64;           // Q_UNCERTAIN
  return 0;                                // Q_BAD
}

inline void loopPrint(LoopState s) {
  if      (s == LOOP_OK)   Serial.print(F("GOOD 192"));
  else if (s == LOOP_EDGE) Serial.print(F("UNCERTAIN 64"));
  else if (s == LOOP_LOW)  Serial.print(F("BAD LOW 0"));
  else if (s == LOOP_HIGH) Serial.print(F("BAD HIGH 0"));
  else                     Serial.print(F("BAD COMM 0"));
}

#endif
