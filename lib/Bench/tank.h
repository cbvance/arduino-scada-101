// tank.h - the program of Pecan Flat RTU-2, at tank T-200: one level,
// two alarms on it, and a float switch that does not depend on it.
// 101 Arduino SCADA Projects, Part X. For the Uno R3. Include after
// inputs.h, analog.h, and logic.h.
//
// LT_200 is a 1 to 5 V signal on A0: 1 V is 0 ft, 5 V is 25 ft. On the
// bench a potentiometer stands in for the transmitter. A 100 k
// resistor from A0 to 0 V pulls a broken wire to 0 V, and anything
// under 0.8 V is reported as a bad signal and not as an empty tank.
// LSHH_200 is the high-high float on D4. Its contact is closed when
// all is well and opens on high level, so a broken wire reads high.
#ifndef TANK_H
#define TANK_H

const uint8_t PIN_LT200 = A0;
const float   LT200_BAD_V = 0.8;       // below this: no signal

enum { I_LSHH, TANK_DI_N };
DiPoint DI[TANK_DI_N] = {
  // tag          pin  TB2  activeLow  pullup
  { "LSHH_200",   4,   3,   false,     true },   // open circuit = TRUE
};

AiPoint lt200 = { "LT_200", 1, "ft", 1.0, 5.0, 0.0, 25.0, 0, 0, Q_BAD };
AnaAlarm lah200 = { "LAH_200", true,  18.0, 1.0, { 3000, 0, false, false }, false, 0 };
AnaAlarm lal200 = { "LAL_200", false, 4.0,  1.0, { 3000, 0, false, false }, false, 0 };
Ton      ltBadFor  = { 1000, 0, false, false };  // bad for a second: BAD
Ton      ltGoodFor = { 3000, 0, false, false };  // good for three: GOOD

uint16_t heartbeat = 0;
uint32_t ltSum = 0;
uint8_t  ltN = 0, tick = 0;
float    ltBefore = 0;                  // the level one reading ago

inline bool tankHealthy() {
  return !DI[I_LSHH].state && !lah200.active && !lal200.active
         && lt200.quality == Q_GOOD;
}

// 10 ms task: the float, and one more reading toward the average.
inline void tankInputs() {
  diScan(DI, TANK_DI_N);
  ltSum += analogRead(PIN_LT200);
  ltN++;
}

// 100 ms task: the average of ten readings becomes the level.
inline void tankControl() {
  float volts = ltN ? (ltSum / (float)ltN) * 5.0 / 1023.0 : 0.0;
  ltSum = 0;
  ltN = 0;
  bool low  = volts < LT200_BAD_V;
  bool bad  = tonUpdate(ltBadFor, low);
  bool good = tonUpdate(ltGoodFor, !low);
  if (low) {
    // The reading just before the wire broke was taken while it was
    // breaking. Go back one, and stop calling the value good.
    if (lt200.quality == Q_GOOD) {
      lt200.value   = ltBefore;
      lt200.quality = Q_UNCERTAIN;
    }
    if (bad) aiHold(lt200, volts);       // low for a second: BAD
  } else if (good) {
    ltBefore = lt200.value;
    aiUpdate(lt200, volts, Q_GOOD);      // good for three: GOOD again
  }
  bool ok = lt200.quality == Q_GOOD;
  alarmUpdate(lah200, lt200.value, ok);
  alarmUpdate(lal200, lt200.value, ok);
  if (++tick >= 10) { tick = 0; heartbeat++; }
}

inline void tankPrint() {
  aiPrint(lt200, 2, 2);
  Serial.print(F("LSHH_200 "));  Serial.println(DI[I_LSHH].state ? F("HIGH-HIGH") : F("normal"));
  Serial.print(F("LAH_200 "));   Serial.print(lah200.active ? F("ACTIVE") : F("clear"));
  Serial.print(F(" at "));       Serial.print(lah200.limit, 2);
  Serial.print(F("   LAL_200 ")); Serial.print(lal200.active ? F("ACTIVE") : F("clear"));
  Serial.print(F(" at "));       Serial.println(lal200.limit, 2);
  Serial.print(F("XA_200 "));    Serial.println(tankHealthy() ? F("healthy") : F("ALARM"));
}

#endif
