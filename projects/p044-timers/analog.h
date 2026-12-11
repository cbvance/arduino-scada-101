// analog.h - scaled analog points for 101 Arduino SCADA Projects.
// Introduced in Project 19. Include after bench.h.
// tools/sync-bench.sh copies this file into every project that uses it.
#ifndef ANALOG_H
#define ANALOG_H
#include <Arduino.h>

// Quality codes are the OPC ones, so they pass unchanged to an HMI.
const uint8_t Q_GOOD      = 192;
const uint8_t Q_UNCERTAIN = 64;
const uint8_t Q_BAD       = 0;

struct AiPoint {
  const char *tag;
  uint8_t     tb;          // TB1 terminal number, 0 if none
  const char *units;
  float       inLo, inHi;  // signal at the bottom and top of the range
  float       euLo, euHi;  // engineering value at those two signals
  float       in;          // latest signal
  float       value;       // latest engineering value
  uint8_t     quality;     // starts at 0, which is Q_BAD: bad until read
};

// The one place scaling is done: a straight line through two points.
inline float aiScale(const AiPoint &p, float in) {
  return p.euLo + (in - p.inLo) * (p.euHi - p.euLo) / (p.inHi - p.inLo);
}

// A good new reading: store it, scale it, mark it.
inline void aiUpdate(AiPoint &p, float in, uint8_t quality = Q_GOOD) {
  p.in      = in;
  p.value   = aiScale(p, in);
  p.quality = quality;
}

// A bad reading: keep the signal for diagnosis, hold the last value.
inline void aiHold(AiPoint &p, float in) {
  p.in      = in;
  p.quality = Q_BAD;
}

inline void aiPrintQuality(uint8_t q) {
  if      (q == Q_GOOD)      Serial.print(F("GOOD "));
  else if (q == Q_UNCERTAIN) Serial.print(F("UNCERTAIN "));
  else                       Serial.print(F("BAD "));
  Serial.print(q);
}

// tag, signal, value, units, quality on one line.
inline void aiPrint(const AiPoint &p, uint8_t inDecimals, uint8_t euDecimals) {
  Serial.print(p.tag);                   Serial.print(F("  "));
  Serial.print(p.in, inDecimals);        Serial.print(F("  "));
  Serial.print(p.value, euDecimals);     Serial.print(' ');
  Serial.print(p.units);                 Serial.print(F("  "));
  aiPrintQuality(p.quality);
  Serial.println();
}

#endif
