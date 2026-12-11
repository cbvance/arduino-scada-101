// ssd1306.h - a 128 x 64 OLED on I2C, and enough drawing for a trend.
// 101 Arduino SCADA Projects, Part VIII. No library. Needs font5x7.h.
//
// The picture is drawn in memory, 1024 bytes, one bit a dot. oledShow()
// asks for it to be sent, and oledStep() sends it one strip of 128 x 8
// dots each scan, so a full picture takes eight scans and no scan
// waits long. Draw the next picture only when oledBusy() is false.
#ifndef SSD1306_H
#define SSD1306_H
#include <Wire.h>
#include "font5x7.h"

#ifndef OLED_ADDR
#define OLED_ADDR 0x3C
#endif
const uint8_t OLED_W = 128, OLED_H = 64;

uint8_t  oled[OLED_W * OLED_H / 8];
uint8_t  oledPage = 8;                 // 8: nothing waiting to be sent
bool     oledOk = false;
uint16_t oledErrors = 0, oledFrames = 0;
uint32_t oledRetryMs = 0;

inline bool oledCommands(const uint8_t *c, uint8_t n) {
  Wire.beginTransmission((uint8_t)OLED_ADDR);
  Wire.write((uint8_t)0x00);                     // what follows: commands
  for (uint8_t i = 0; i < n; i++) Wire.write(c[i]);
  if (Wire.endTransmission() == 0) return true;
  oledErrors++;
  oledOk = false;
  return false;
}

inline bool oledBegin() {
  static const uint8_t init[] = {
    0xAE,              // display off
    0xD5, 0x80,        // clock
    0xA8, 0x3F,        // 64 rows
    0xD3, 0x00,        // no offset
    0x40,              // start at row 0
    0x8D, 0x14,        // charge pump on: the panel needs about 7 V
    0x20, 0x00,        // after each byte, move right, then down
    0xA1, 0xC8,        // left to right, top to bottom
    0xDA, 0x12,        // the way this panel's rows are wired
    0x81, 0xCF,        // contrast
    0xD9, 0xF1, 0xDB, 0x40,
    0xA4, 0xA6,        // show the memory, 1 = lit
    0xAF,              // display on
  };
  Wire.begin();
  oledOk = oledCommands(init, sizeof(init));
  return oledOk;
}

inline void oledClear() { memset(oled, 0, sizeof(oled)); }
inline void oledDot(int16_t x, int16_t y, bool on = true) {
  if (x < 0 || y < 0 || x >= OLED_W || y >= OLED_H) return;
  if (on) oled[(y / 8) * OLED_W + x] |=  (1 << (y % 8));
  else    oled[(y / 8) * OLED_W + x] &= ~(1 << (y % 8));
}
inline void oledHLine(int16_t x, int16_t y, int16_t w, uint8_t every = 1) {
  for (int16_t i = 0; i < w; i += every) oledDot(x + i, y);
}
inline void oledVLine(int16_t x, int16_t y, int16_t h, uint8_t every = 1) {
  for (int16_t i = 0; i < h; i += every) oledDot(x, y + i);
}
// A line between two points, for joining the samples of a trend.
inline void oledLineTo(int16_t x0, int16_t y0, int16_t x1, int16_t y1) {
  int16_t dx = abs(x1 - x0), dy = -abs(y1 - y0);
  int16_t sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy;
  for (;;) {
    oledDot(x0, y0);
    if (x0 == x1 && y0 == y1) return;
    int16_t e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}
// Text, 6 dots a character. inverse: dark on a lit block.
inline void oledText(int16_t x, int16_t y, const char *s, bool inverse = false) {
  for (; *s; s++, x += 6) {
    for (uint8_t col = 0; col < 6; col++) {
      uint8_t bits = col < 5 ? fontColumn(*s, col) : 0;
      for (uint8_t row = 0; row < 8; row++) {
        bool on = (bits >> row) & 1;
        oledDot(x + col, y + row, on != inverse);
      }
    }
  }
}

inline bool oledBusy() { return oledPage < 8; }
inline void oledShow() { oledPage = 0; }

// Call every scan. Sends one strip, 128 bytes, in messages of 16.
inline void oledStep() {
  if (!oledOk) {
    if (millis() - oledRetryMs < 2000) return;
    oledRetryMs = millis();
    if (!oledBegin()) return;
    oledPage = 0;                      // it has forgotten the picture
  }
  if (oledPage >= 8) return;
  const uint8_t where[] = { 0x21, 0, 127, 0x22, oledPage, oledPage };
  if (!oledCommands(where, sizeof(where))) return;
  const uint8_t *p = oled + oledPage * OLED_W;
  for (uint8_t at = 0; at < OLED_W; at += 16) {
    Wire.beginTransmission((uint8_t)OLED_ADDR);
    Wire.write((uint8_t)0x40);                   // what follows: dots
    for (uint8_t i = 0; i < 16; i++) Wire.write(p[at + i]);
    if (Wire.endTransmission() != 0) {
      oledErrors++;
      oledOk = false;
      return;
    }
  }
  if (++oledPage == 8) oledFrames++;
}

#endif
