// ds3231.h - the DS3231 real time clock, on I2C at address 0x68. It
// keeps the time on a coin cell while everything else is off.
// Explained in Project 75. Include after clock.h. No library.
// Registers 0 to 6 hold seconds, minutes, hours, weekday, date, month,
// year, each as two decimal digits packed in a byte (BCD). The clock
// is kept in UTC.
#ifndef DS3231_H
#define DS3231_H
#include <Wire.h>

const uint8_t RTC_ADDR = 0x68;

inline uint8_t toBcd(uint8_t v)   { return (v / 10) << 4 | (v % 10); }
inline uint8_t fromBcd(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }

inline bool rtcReadRegs(uint8_t first, uint8_t *buf, uint8_t n) {
  Wire.beginTransmission(RTC_ADDR);
  Wire.write(first);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom(RTC_ADDR, n) != n) return false;
  for (uint8_t i = 0; i < n; i++) buf[i] = Wire.read();
  return true;
}

// True if the chip answers and its oscillator has not stopped since
// the time was last set. A stopped oscillator means a dead or missing
// cell: the time in the chip cannot be trusted.
inline bool rtcTrusted() {
  uint8_t status;
  return rtcReadRegs(0x0F, &status, 1) && !(status & 0x80);
}

inline bool rtcRead(uint32_t &epochS) {
  uint8_t r[7];
  if (!rtcReadRegs(0x00, r, 7)) return false;
  DateTime t;
  t.second = fromBcd(r[0] & 0x7F);
  t.minute = fromBcd(r[1]);
  t.hour   = fromBcd(r[2] & 0x3F);                 // 24 hour mode
  t.day    = fromBcd(r[4]);
  t.month  = fromBcd(r[5] & 0x1F);
  t.year   = 2000 + fromBcd(r[6]);
  epochS = toEpoch(t);
  return true;
}

inline bool rtcWrite(uint32_t epochS) {
  DateTime t = toDateTime(epochS);
  Wire.beginTransmission(RTC_ADDR);
  Wire.write((uint8_t)0x00);
  Wire.write(toBcd(t.second));
  Wire.write(toBcd(t.minute));
  Wire.write(toBcd(t.hour));
  Wire.write((uint8_t)1);                          // weekday: not used
  Wire.write(toBcd(t.day));
  Wire.write(toBcd(t.month));
  Wire.write(toBcd(t.year - 2000));
  if (Wire.endTransmission() != 0) return false;
  // Clear the oscillator-stopped flag: the time is good from now.
  uint8_t status;
  if (!rtcReadRegs(0x0F, &status, 1)) return false;
  Wire.beginTransmission(RTC_ADDR);
  Wire.write((uint8_t)0x0F);
  Wire.write(status & 0x7F);
  return Wire.endTransmission() == 0;
}

// The chip measures its own temperature to hold its accuracy.
inline bool rtcTemperatureF(float &f) {
  uint8_t r[2];
  if (!rtcReadRegs(0x11, r, 2)) return false;
  float c = (int8_t)r[0] + (r[1] >> 6) * 0.25;
  f = c * 9.0 / 5.0 + 32.0;
  return true;
}

// At power-up: take the time from the chip, if it can be trusted.
inline bool rtcToClock() {
  uint32_t s;
  if (!rtcTrusted() || !rtcRead(s) || s < 1704067200UL) return false;   // 2024
  clockSet((uint64_t)s * 1000, "RTC");
  return true;
}
// After an NTP answer: write the better time into the chip. The chip
// keeps whole seconds, so the time is rounded to the nearest one and
// can be half a second out.
inline bool rtcFromClock() {
  uint64_t now = clockNow();
  return rtcWrite((uint32_t)((now + 500) / 1000));
}

#endif
