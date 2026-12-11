// xpt2046.h - the resistive touch panel on the common 2.8 in TFT
// module. 101 Arduino SCADA Projects, Part VIII. No library.
// It shares the SPI pins of the display.
//
// In config.h: TOUCH_CS, TOUCH_IRQ, and the four numbers found by the
// "cal" command: TOUCH_X0, TOUCH_X1 (raw at the left and right
// edges) and TOUCH_Y0, TOUCH_Y1 (raw at the top and bottom).
//
// A resistive panel is noisy at the moment a finger lands or lifts.
// A touch counts when three readings in a row agree, and a button
// acts when the finger is lifted from it, not when it lands.
//
// Written from the controller's command bytes as remembered. If the
// touch runs the wrong way or along the wrong axis, calibration will
// show it: see TOUCH_SWAP.
#ifndef XPT2046_H
#define XPT2046_H
#include <SPI.h>

#ifndef TOUCH_SWAP
#define TOUCH_SWAP 1                   // the panel's axes against the screen's
#endif
SPISettings touchSpi(2000000, MSBFIRST, SPI_MODE0);

struct Touch {
  bool     down;             // a steady touch, now
  int16_t  x, y;             // on the screen, in dots
  uint16_t rawX, rawY;
  bool     released;         // true for one call: the finger just lifted
  int16_t  upX, upY;         // where it was when it lifted
  uint8_t  agree;
  uint32_t lastMs;
  uint16_t touches;
};
Touch touch;

inline void touchBegin() {
  pinMode(TOUCH_CS, OUTPUT);
  digitalWrite(TOUCH_CS, HIGH);
  pinMode(TOUCH_IRQ, INPUT);
}
// One 12 bit reading. 0xD0 asks for X, 0x90 for Y.
inline uint16_t touchAxis(uint8_t command) {
  SPI.transfer(command);
  uint16_t hi = SPI.transfer(0), lo = SPI.transfer(0);
  return ((hi << 8) | lo) >> 3;
}
inline void touchRaw(uint16_t &x, uint16_t &y) {
  uint32_t sx = 0, sy = 0;
  SPI.beginTransaction(touchSpi);
  digitalWrite(TOUCH_CS, LOW);
  touchAxis(0xD0);                     // the first reading is thrown away
  for (uint8_t i = 0; i < 4; i++) {
    sx += touchAxis(0xD0);
    sy += touchAxis(0x90);
  }
  digitalWrite(TOUCH_CS, HIGH);
  SPI.endTransaction();
  x = sx / 4;
  y = sy / 4;
}
inline int16_t touchScale(uint16_t raw, uint16_t r0, uint16_t r1, int16_t size) {
  int32_t v = ((int32_t)raw - r0) * (size - 1) / ((int32_t)r1 - r0);
  return v < 0 ? 0 : v >= size ? size - 1 : (int16_t)v;
}

// Call every scan. Reads the panel every 10 ms.
inline void touchPoll(int16_t width, int16_t height) {
  touch.released = false;
  if (millis() - touch.lastMs < 10) return;
  touch.lastMs = millis();
  if (digitalRead(TOUCH_IRQ) == HIGH) {            // nothing touching
    if (touch.down) {
      touch.released = true;
      touch.upX = touch.x;
      touch.upY = touch.y;
    }
    touch.down = false;
    touch.agree = 0;
    return;
  }
  uint16_t rx, ry;
  touchRaw(rx, ry);
  bool near = abs((int)rx - (int)touch.rawX) < 80 && abs((int)ry - (int)touch.rawY) < 80;
  touch.rawX = rx;
  touch.rawY = ry;
  touch.agree = near ? touch.agree + 1 : 0;
  if (touch.agree < 2) return;                     // three in a row
  touch.agree = 2;
  uint16_t ax = TOUCH_SWAP ? ry : rx, ay = TOUCH_SWAP ? rx : ry;
  touch.x = touchScale(ax, TOUCH_X0, TOUCH_X1, width);
  touch.y = touchScale(ay, TOUCH_Y0, TOUCH_Y1, height);
  if (!touch.down) touch.touches++;
  touch.down = true;
}

#endif
