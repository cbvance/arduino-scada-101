// ads1115.h - the ADS1115 16-bit converter as the bench analog input
// card. Introduced in Project 21. Include after bench.h.
// Uses only Wire, which comes with every Arduino core. No library.
// Four single-ended channels, 4.096 V full scale, 125 uV per count.
// adsScan() never waits for a conversion: call it from a 10 ms task.
// Each call collects the conversion started by the call before and
// starts the next channel, so each channel refreshes every 40 ms.
#ifndef ADS1115_H
#define ADS1115_H
#include <Arduino.h>
#include <Wire.h>

const uint8_t ADS_ADDR     = 0x48;       // ADDR pin to GND
const uint8_t ADS_CHANNELS = 4;
const float   ADS_VOLTS_PER_COUNT = 0.000125;

int16_t adsRaw[ADS_CHANNELS];            // latest count per channel
bool    adsOk      = false;              // false: the chip is not answering
uint8_t adsCh      = 0;                  // channel now converting
bool    adsPending = false;              // a conversion is under way
uint8_t adsFails   = 0;                  // failed bus calls in a row

inline void adsBegin() {
  Wire.begin();
  Wire.setClock(400000);
#if defined(WIRE_HAS_TIMEOUT)
  Wire.setWireTimeout(3000, true);       // never hang the scan on a dead bus
#endif
}

// Start one conversion on one channel. False if the chip did not answer.
inline bool adsStart(uint8_t ch) {
  uint16_t cfg = 0x8000              // start a single conversion
               | ((4 + ch) << 12)    // this channel against ground
               | 0x0200              // range: 4.096 V full scale
               | 0x0100              // single-shot mode
               | 0x0080              // 128 samples per second
               | 0x0003;             // comparator off
  Wire.beginTransmission(ADS_ADDR);
  Wire.write(0x01);                  // config register
  Wire.write((uint8_t)(cfg >> 8));
  Wire.write((uint8_t)(cfg & 0xFF));
  return Wire.endTransmission() == 0;
}

// Read the conversion register. False if the chip did not answer.
inline bool adsFetch(int16_t &result) {
  Wire.beginTransmission(ADS_ADDR);
  Wire.write(0x00);                  // conversion register
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom(ADS_ADDR, (uint8_t)2) != 2) return false;
  uint8_t hi = Wire.read();
  uint8_t lo = Wire.read();
  result = (int16_t)((hi << 8) | lo);
  return true;
}

// Call from a 10 ms task. A conversion takes 8 ms.
inline void adsScan() {
  bool ok = true;
  if (adsPending) {
    int16_t v;
    if (adsFetch(v)) adsRaw[adsCh] = v;
    else             ok = false;
    adsCh = (adsCh + 1) % ADS_CHANNELS;
  }
  adsPending = adsStart(adsCh);
  if (!adsPending) ok = false;
  if (ok) {
    adsFails = 0;
    adsOk    = true;
  } else if (adsFails < 3 && ++adsFails >= 3) {
    adsOk = false;                   // three in a row: declare it dead
  }
}

inline float adsVolts(uint8_t ch) {
  return adsRaw[ch] * ADS_VOLTS_PER_COUNT;
}

// Loop current through a shunt on a channel, in milliamps.
inline float adsLoop_mA(uint8_t ch, float shuntOhms) {
  return adsVolts(ch) / shuntOhms * 1000.0;
}

#endif
