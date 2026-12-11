// aout.h - analog outputs through an MCP4725 for 101 Arduino SCADA
// Projects. Introduced in Project 34. Include after bench.h.
// Uses only Wire. Define DAC_ADDR in config.h: 0x62 for the Adafruit
// board, 0x60 for most others.
#ifndef AOUT_H
#define AOUT_H
#include <Arduino.h>
#include <Wire.h>

#ifndef DAC_ADDR
#define DAC_ADDR 0x62
#endif

struct AoPoint {
  const char *tag;
  uint8_t     tb;          // TB1 terminal number
  const char *units;
  float       euLo, euHi;      // engineering value at the two ends
  uint16_t    codeLo, codeHi;  // converter code at those two values
  float       value;           // last value written
  uint16_t    code;            // last code written
};

// Engineering value to converter code. aiScale run backward, clamped.
inline uint16_t aoCode(const AoPoint &p, float eu) {
  if (eu < p.euLo) eu = p.euLo;
  if (eu > p.euHi) eu = p.euHi;
  float span = (eu - p.euLo) / (p.euHi - p.euLo);
  return (uint16_t)(p.codeLo + span * (p.codeHi - p.codeLo) + 0.5);
}

// One write to the converter. False if it did not answer.
inline bool dacWrite(uint16_t code) {
  if (code > 4095) code = 4095;
  Wire.beginTransmission((uint8_t)DAC_ADDR);
  Wire.write((uint8_t)(code >> 8));     // top 4 bits, fast mode
  Wire.write((uint8_t)(code & 0xFF));   // bottom 8 bits
  return Wire.endTransmission() == 0;
}

// Write the output and also the memory used at the next power-up.
// The chip is busy for up to 50 ms afterward. Do not call every scan.
inline bool dacStore(uint16_t code) {
  if (code > 4095) code = 4095;
  Wire.beginTransmission((uint8_t)DAC_ADDR);
  Wire.write((uint8_t)0x60);            // write DAC register and EEPROM
  Wire.write((uint8_t)(code >> 4));     // top 8 bits
  Wire.write((uint8_t)((code & 0x0F) << 4));   // bottom 4 bits
  return Wire.endTransmission() == 0;
}

inline bool aoWrite(AoPoint &p, float eu) {
  p.code  = aoCode(p, eu);
  p.value = (eu < p.euLo) ? p.euLo : ((eu > p.euHi) ? p.euHi : eu);
  return dacWrite(p.code);
}

// Print every I2C address that answers.
inline void i2cScan() {
  for (uint8_t a = 8; a < 120; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      Serial.print(F("0x"));  Serial.print(a, HEX);  Serial.print(' ');
    }
  }
  Serial.println();
}

#endif
