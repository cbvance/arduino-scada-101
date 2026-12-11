// powerfail.h - watching the supply, so that its loss is an event the
// program handles and not something that merely happens to it.
// 101 Arduino SCADA Projects, Part IX. For the station (Uno R3).
//
// The 24 V bus is read on A0 through the divider of Project 5:
// R1 47 k from the bus to A0, R2 10 k from A0 to common, so A0 sees
// 10/57 of the bus. With the hold-up capacitor of Project 92 on the
// controller's side of a diode, the bus falls at once when the supply
// is lost while the controller runs on for a second or more. That
// second is what this file is for.
//
// Set the two hooks. powerFail() runs once, when the bus has been
// low for two readings. powerBack() runs once, when it has been good
// again for PW_RETURN_MS. Call powerStep() every 10 ms.
#ifndef POWERFAIL_H
#define POWERFAIL_H

#ifndef PW_FAIL_V
#define PW_FAIL_V 19.0                 // below this: the supply is going
#endif
#ifndef PW_GOOD_V
#define PW_GOOD_V 21.0                 // above this: it is back
#endif
#ifndef PW_RETURN_MS
#define PW_RETURN_MS 2000              // and has stayed back this long
#endif
const uint8_t PIN_BUS = A0;
const float   BUS_V_PER_COUNT = 5.0 * 5.7 / 1023.0;

enum PwState : uint8_t { PW_GOOD, PW_FAILED, PW_RETURNING };
PwState  pwState = PW_GOOD;
float    pwVolts = 24.0, pwLowest = 99.0;
uint8_t  pwLow = 0;
uint32_t pwMs = 0;
uint16_t pwDips = 0;                   // failures seen since this start
void   (*powerFail)() = nullptr;
void   (*powerBack)() = nullptr;

inline void powerStep() {
  pwVolts = analogRead(PIN_BUS) * BUS_V_PER_COUNT;
  if (pwVolts < pwLowest) pwLowest = pwVolts;
  switch (pwState) {
    case PW_GOOD:
      pwLow = (pwVolts < PW_FAIL_V) ? pwLow + 1 : 0;
      if (pwLow >= 2) {                // two in a row: not a glitch
        pwState = PW_FAILED;
        pwDips++;
        if (powerFail) powerFail();    // first, and fast
      }
      break;
    case PW_FAILED:
      if (pwVolts > PW_GOOD_V) { pwState = PW_RETURNING; pwMs = millis(); }
      break;
    case PW_RETURNING:
      if (pwVolts < PW_FAIL_V) pwState = PW_FAILED;
      else if (millis() - pwMs >= PW_RETURN_MS) {
        pwState = PW_GOOD;
        pwLow = 0;
        if (powerBack) powerBack();
      }
      break;
  }
}

inline void powerPrint() {
  Serial.print(F("bus "));          Serial.print(pwVolts, 1);
  Serial.print(F(" V  lowest "));   Serial.print(pwLowest, 1);
  Serial.print(F(" V  "));
  Serial.print(pwState == PW_GOOD ? F("GOOD") : pwState == PW_FAILED ? F("FAILED") : F("RETURNING"));
  Serial.print(F("  dips "));       Serial.println(pwDips);
}

#endif
