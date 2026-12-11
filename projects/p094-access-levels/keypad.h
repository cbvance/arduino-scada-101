// keypad.h - a 4 x 4 matrix keypad, without a library and without
// waiting. 101 Arduino SCADA Projects, Part VIII.
//
// Eight wires: four rows, four columns. A key joins one row to one
// column. The columns are inputs with pull-ups. Each row in turn is
// pulled LOW, and a column that reads LOW has its key down.
// A key counts when three looks in a row, 5 ms apart, find it the
// only key down, and it counts once. Two keys down together count as no key at all.
//
// In config.h:  #define KEYPAD_ROWS { 3, 4, 5, 6 }
//               #define KEYPAD_COLS { 7, 8, 9, A0 }
#ifndef KEYPAD_H
#define KEYPAD_H

const char KP_KEYS[4][4] = {
  { '1', '2', '3', 'A' },
  { '4', '5', '6', 'B' },
  { '7', '8', '9', 'C' },
  { '*', '0', '#', 'D' },
};
const uint8_t KP_ROW[4] = KEYPAD_ROWS;
const uint8_t KP_COL[4] = KEYPAD_COLS;
const uint8_t KP_SCAN_MS = 5, KP_STABLE = 2;

uint32_t kpLastMs = 0;
char     kpSeen = 0, kpHeld = 0;
uint8_t  kpStable = 0;
uint16_t kpPresses = 0, kpDouble = 0;

inline void keypadBegin() {
  for (uint8_t i = 0; i < 4; i++) {
    pinMode(KP_ROW[i], INPUT);           // not driven until its turn
    pinMode(KP_COL[i], INPUT_PULLUP);
  }
}

// What is down right now: a key, 0 for none, 1 for more than one.
inline char keypadRaw() {
  char key = 0;
  uint8_t down = 0;
  for (uint8_t r = 0; r < 4; r++) {
    pinMode(KP_ROW[r], OUTPUT);
    digitalWrite(KP_ROW[r], LOW);
    delayMicroseconds(5);                // let the wire settle
    for (uint8_t c = 0; c < 4; c++) {
      if (digitalRead(KP_COL[c]) == LOW) {
        key = KP_KEYS[r][c];
        down++;
      }
    }
    pinMode(KP_ROW[r], INPUT);
  }
  return down == 0 ? 0 : down == 1 ? key : 1;
}

// Call every scan. Returns a key once, when it goes down, else 0.
inline char keypadPoll() {
  if (millis() - kpLastMs < KP_SCAN_MS) return 0;
  kpLastMs = millis();
  char now = keypadRaw();
  if (now != kpSeen) {
    kpSeen = now;
    kpStable = 0;
    return 0;
  }
  if (kpStable < KP_STABLE && ++kpStable < KP_STABLE) return 0;
  if (now == kpHeld) return 0;           // still the same key, or still none
  kpHeld = now;
  if (now == 1) { kpDouble++; return 0; }
  if (now == 0) return 0;                // released
  kpPresses++;
  return now;
}

#endif
