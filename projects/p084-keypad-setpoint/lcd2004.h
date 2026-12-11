// lcd2004.h - a 20 x 4 character LCD (HD44780) behind a PCF8574 I2C
// backpack. 101 Arduino SCADA Projects, Part VIII. No library.
//
// The sketch never writes to the glass. It writes to a picture of
// the screen in memory, lcdWant, and lcdStep() sends the display only
// the characters that differ from what it already shows, a few each
// scan. Nothing is cleared, so nothing flickers, and a scan is never
// held up by the display.
//
// Backpack wiring, the usual one: P0 RS, P1 RW, P2 EN, P3 backlight,
// P4 to P7 data D4 to D7. Address 0x27, or 0x3F on some.
#ifndef LCD2004_H
#define LCD2004_H
#include <Wire.h>

#ifndef LCD_ADDR
#define LCD_ADDR 0x27
#endif
#ifndef LCD_CELLS_PER_SCAN
#define LCD_CELLS_PER_SCAN 4
#endif
const uint8_t LCD_COLS = 20, LCD_ROWS = 4;
const uint8_t LCD_RS = 0x01, LCD_EN = 0x04, LCD_BL = 0x08;
const uint8_t LCD_ROW_ADDR[4] = { 0x00, 0x40, 0x14, 0x54 };

char     lcdWant[LCD_ROWS][LCD_COLS];
char     lcdHave[LCD_ROWS][LCD_COLS];
bool     lcdOk = false;
uint16_t lcdErrors = 0;
uint32_t lcdRetryMs = 0, lcdSent = 0;
int8_t   lcdCursorRow = -1, lcdCursorCol = -1;   // where the display will write next

// Four bits on D4 to D7, clocked in by a pulse on EN.
inline void lcdNibbleTo(uint8_t nibble, uint8_t flags) {
  uint8_t v = (nibble << 4) | flags | LCD_BL;
  Wire.write(v | LCD_EN);
  Wire.write(v);
}
// One byte, as two nibbles, in one I2C message. rs: 0 command, 1 data.
inline bool lcdByte(uint8_t value, uint8_t rs) {
  Wire.beginTransmission((uint8_t)LCD_ADDR);
  lcdNibbleTo(value >> 4, rs);
  lcdNibbleTo(value & 0x0F, rs);
  if (Wire.endTransmission() == 0) return true;
  lcdErrors++;
  lcdOk = false;
  return false;
}
inline bool lcdNibble(uint8_t nibble) {
  Wire.beginTransmission((uint8_t)LCD_ADDR);
  lcdNibbleTo(nibble, 0);
  return Wire.endTransmission() == 0;
}

// The power-up ritual from the HD44780 data sheet: three times "8
// bit", then "4 bit", then the real settings. About 70 ms, once.
inline bool lcdBegin() {
  Wire.begin();
  delay(50);
  bool ok = lcdNibble(0x03);
  delay(5);
  lcdNibble(0x03);
  delay(1);
  lcdNibble(0x03);
  lcdNibble(0x02);
  ok = ok && lcdByte(0x28, 0);         // 4 bit, 2 "lines", 5 x 8 dots
  lcdByte(0x08, 0);                    // display off
  lcdByte(0x01, 0);                    // clear
  delay(2);
  lcdByte(0x06, 0);                    // write left to right
  lcdByte(0x0C, 0);                    // display on, no cursor
  memset(lcdHave, ' ', sizeof(lcdHave));
  lcdCursorRow = -1;
  lcdOk = ok;
  return ok;
}

inline void lcdClearWant() { memset(lcdWant, ' ', sizeof(lcdWant)); }

// Text at a place. What runs past the right edge is dropped.
inline void lcdAt(uint8_t row, uint8_t col, const char *text) {
  if (row >= LCD_ROWS) return;
  for (; *text && col < LCD_COLS; col++) lcdWant[row][col] = *text++;
}
// A whole line: the text, then spaces to the edge.
inline void lcdLine(uint8_t row, const char *text) {
  if (row >= LCD_ROWS) return;
  uint8_t col = 0;
  for (; *text && col < LCD_COLS; col++) lcdWant[row][col] = *text++;
  for (; col < LCD_COLS; col++) lcdWant[row][col] = ' ';
}

// Call every scan. Sends at most LCD_CELLS_PER_SCAN characters. If
// the display has stopped answering, tries to start it every 2 s.
inline void lcdStep() {
  if (!lcdOk) {
    if (millis() - lcdRetryMs < 2000) return;
    lcdRetryMs = millis();
    if (!lcdBegin()) return;
  }
  uint8_t budget = LCD_CELLS_PER_SCAN;
  for (uint8_t r = 0; r < LCD_ROWS && budget; r++) {
    for (uint8_t c = 0; c < LCD_COLS && budget; c++) {
      if (lcdWant[r][c] == lcdHave[r][c]) continue;
      // The display moves on one place after each character, so a
      // run of changes needs its address sent only once.
      if (lcdCursorRow != r || lcdCursorCol != c) {
        if (!lcdByte(0x80 | (LCD_ROW_ADDR[r] + c), 0)) return;
      }
      if (!lcdByte((uint8_t)lcdWant[r][c], 1)) return;
      lcdHave[r][c] = lcdWant[r][c];
      lcdCursorRow = r;
      lcdCursorCol = c + 1;
      if (lcdCursorCol >= LCD_COLS) lcdCursorRow = -1;
      lcdSent++;
      budget--;
    }
  }
}

inline void lcdPrintStatus() {
  Serial.print(F("lcd "));
  Serial.print(lcdOk ? F("ok") : F("NOT ANSWERING"));
  Serial.print(F("  characters sent ")); Serial.print(lcdSent);
  Serial.print(F("  errors "));          Serial.println(lcdErrors);
}

#endif
