// entry.h - entering a number on a keypad, one key at a time.
// 101 Arduino SCADA Projects, Part VIII. No hardware in this file:
// it is given keys and it says what happened.
//
// An entry goes: choose, type, ENTER, read it back, ENTER again.
// Nothing leaves this file until the second ENTER. A value outside
// the limits is refused here, before it is ever sent, and an entry
// left alone for ENTRY_TIMEOUT_MS is abandoned.
//
// Keys: 0-9; '*' the decimal point; 'B' back one; 'C' cancel;
// '#' ENTER.
#ifndef ENTRY_H
#define ENTRY_H

#ifndef ENTRY_TIMEOUT_MS
#define ENTRY_TIMEOUT_MS 15000
#endif

enum EntryState  : uint8_t { EN_IDLE, EN_EDIT, EN_CONFIRM };
enum EntryResult : uint8_t { ER_NONE, ER_CHANGED, ER_ASK, ER_COMMIT,
                             ER_CANCEL, ER_TIMEOUT, ER_RANGE, ER_EMPTY };
struct Entry {
  EntryState state;
  char     text[8];          // what has been typed: at most 7 characters
  uint8_t  len;
  double   lo, hi;           // the limits, in engineering units
  uint8_t  decimals;         // places allowed after the point
  double   value;            // valid in EN_CONFIRM and on ER_COMMIT
  uint32_t lastMs;
};

inline void entryStart(Entry &e, double lo, double hi, uint8_t decimals) {
  e.state = EN_EDIT;
  e.len = 0;
  e.text[0] = '\0';
  e.lo = lo;
  e.hi = hi;
  e.decimals = decimals;
  e.lastMs = millis();
}
inline void entryCancel(Entry &e) { e.state = EN_IDLE; }

inline EntryResult entryKey(Entry &e, char key) {
  if (e.state == EN_IDLE) return ER_NONE;
  e.lastMs = millis();
  if (key == 'C') { e.state = EN_IDLE; return ER_CANCEL; }
  if (e.state == EN_CONFIRM) {
    if (key == '#') { e.state = EN_IDLE; return ER_COMMIT; }
    e.state = EN_EDIT;                   // any other key: back to typing
    if (key != 'B') return ER_CHANGED;
  }
  char *point = strchr(e.text, '.');
  if (key >= '0' && key <= '9') {
    bool room = e.len < sizeof(e.text) - 1;
    bool places = !point || strlen(point + 1) < e.decimals;
    if (room && places) { e.text[e.len++] = key; e.text[e.len] = '\0'; }
    return ER_CHANGED;
  }
  if (key == '*') {
    if (!point && e.decimals > 0 && e.len < sizeof(e.text) - 2) {
      if (e.len == 0) e.text[e.len++] = '0';
      e.text[e.len++] = '.';
      e.text[e.len] = '\0';
    }
    return ER_CHANGED;
  }
  if (key == 'B') {
    if (e.len > 0) e.text[--e.len] = '\0';
    return ER_CHANGED;
  }
  if (key == '#') {
    if (e.len == 0) return ER_EMPTY;
    double v = atof(e.text);
    if (v < e.lo || v > e.hi) return ER_RANGE;   // stays in the editor
    e.value = v;
    e.state = EN_CONFIRM;
    return ER_ASK;
  }
  return ER_NONE;                        // a key with no meaning here
}

// Call every scan. An abandoned entry must not wait for ever with a
// half-typed number that the next person completes by accident.
inline EntryResult entryTick(Entry &e) {
  if (e.state == EN_IDLE || millis() - e.lastMs < ENTRY_TIMEOUT_MS) return ER_NONE;
  e.state = EN_IDLE;
  return ER_TIMEOUT;
}

#endif
