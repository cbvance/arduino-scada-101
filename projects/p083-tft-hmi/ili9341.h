// ili9341.h - a 320 x 240 colour TFT on SPI, and enough drawing for
// an operator screen: filled blocks, frames, and text.
// 101 Arduino SCADA Projects, Part VIII. No library. Needs font5x7.h.
// For a 3.3 V board (the ESP32). The module's logic is 3.3 V.
//
// In config.h: TFT_CS, TFT_DC, TFT_RST. The screen is used on its
// side, 320 wide and 240 high, with (0, 0) at the top left.
//
// Written from the controller's command list as remembered, not
// from the data sheet. If the picture is mirrored or the colours are
// swapped, the byte after 0x36 in tftBegin() is the one to change.
#ifndef ILI9341_H
#define ILI9341_H
#include <SPI.h>
#include "font5x7.h"

const int16_t TFT_W = 320, TFT_H = 240;
// Colours are 16 bits: 5 red, 6 green, 5 blue.
#define RGB565(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))

SPISettings tftSpi(20000000, MSBFIRST, SPI_MODE0);
uint32_t tftPixels = 0;

inline void tftCommand(uint8_t c) {
  digitalWrite(TFT_DC, LOW);
  SPI.transfer(c);
  digitalWrite(TFT_DC, HIGH);
}
inline void tftStart() {
  SPI.beginTransaction(tftSpi);
  digitalWrite(TFT_CS, LOW);
}
inline void tftEnd() {
  digitalWrite(TFT_CS, HIGH);
  SPI.endTransaction();
}

inline void tftBegin() {
  pinMode(TFT_CS, OUTPUT);
  pinMode(TFT_DC, OUTPUT);
  pinMode(TFT_RST, OUTPUT);
  digitalWrite(TFT_CS, HIGH);
  digitalWrite(TFT_DC, HIGH);
  SPI.begin();
  digitalWrite(TFT_RST, LOW);
  delay(20);
  digitalWrite(TFT_RST, HIGH);
  delay(150);
  tftStart();
  tftCommand(0x01);                    // software reset
  tftEnd();
  delay(150);
  tftStart();
  tftCommand(0x11);                    // wake
  tftEnd();
  delay(120);
  tftStart();
  tftCommand(0x3A); SPI.transfer(0x55);  // 16 bits a dot
  tftCommand(0x36); SPI.transfer(0x28);  // on its side; blue-green-red panel
  tftCommand(0x29);                    // display on
  tftEnd();
}

// Says which block of dots the colours that follow are for.
inline void tftWindow(int16_t x, int16_t y, int16_t w, int16_t h) {
  tftCommand(0x2A);
  SPI.transfer(x >> 8);            SPI.transfer(x & 0xFF);
  SPI.transfer((x + w - 1) >> 8);  SPI.transfer((x + w - 1) & 0xFF);
  tftCommand(0x2B);
  SPI.transfer(y >> 8);            SPI.transfer(y & 0xFF);
  SPI.transfer((y + h - 1) >> 8);  SPI.transfer((y + h - 1) & 0xFF);
  tftCommand(0x2C);
}

inline void tftFill(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t colour) {
  if (x < 0) { w += x; x = 0; }
  if (y < 0) { h += y; y = 0; }
  if (x + w > TFT_W) w = TFT_W - x;
  if (y + h > TFT_H) h = TFT_H - y;
  if (w <= 0 || h <= 0) return;
  tftStart();
  tftWindow(x, y, w, h);
  for (int32_t n = (int32_t)w * h; n > 0; n--) {
    SPI.transfer(colour >> 8);
    SPI.transfer(colour & 0xFF);
  }
  tftEnd();
  tftPixels += (uint32_t)w * h;
}
inline void tftFrame(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t colour, uint8_t t = 2) {
  tftFill(x, y, w, t, colour);
  tftFill(x, y + h - t, w, t, colour);
  tftFill(x, y, t, h, colour);
  tftFill(x + w - t, y, t, h, colour);
}

// Text with its own background, so new text covers old without a
// flash of blank between. size 1 is 6 x 8 dots a character.
inline void tftText(int16_t x, int16_t y, const char *s, uint16_t fg, uint16_t bg, uint8_t size = 2) {
  for (; *s; s++, x += 6 * size) {
    if (x < 0 || y < 0 || x + 6 * size > TFT_W || y + 8 * size > TFT_H) continue;
    tftStart();
    tftWindow(x, y, 6 * size, 8 * size);
    for (uint8_t row = 0; row < 8; row++) {
      for (uint8_t rep = 0; rep < size; rep++) {
        for (uint8_t col = 0; col < 6; col++) {
          bool on = col < 5 && ((fontColumn(*s, col) >> row) & 1);
          uint16_t c = on ? fg : bg;
          for (uint8_t k = 0; k < size; k++) {
            SPI.transfer(c >> 8);
            SPI.transfer(c & 0xFF);
          }
        }
      }
    }
    tftEnd();
    tftPixels += 48UL * size * size;
  }
}
// Text in a field of fixed width: padded with spaces, or cut.
inline void tftField(int16_t x, int16_t y, const char *s, uint8_t width,
                     uint16_t fg, uint16_t bg, uint8_t size = 2) {
  char buf[28];
  if (width > sizeof(buf) - 1) width = sizeof(buf) - 1;
  uint8_t n = strlen(s);
  for (uint8_t i = 0; i < width; i++) buf[i] = i < n ? s[i] : ' ';
  buf[width] = '\0';
  tftText(x, y, buf, fg, bg, size);
}

#endif
