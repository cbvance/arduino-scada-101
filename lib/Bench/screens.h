// screens.h - the pages of the LCD panel on GW-1, and the keys that
// move between them. 101 Arduino SCADA Projects, Part VIII.
// Include last. It uses whatever was included before it:
//   lcd2004.h and edge.h        always: the overview
//   keypad.h and entry.h        Project 84: setpoint entry
//   alarms.h                    Project 86: the alarm summary
//   events.h                    Project 88: the journal
//
// Keys on the overview:  A setpoints   D alarms   B journal
// Keys on any other page: C goes back to the overview.
//
// Two rules run through every page.
//   A value that is old is not shown. Dashes are shown, and how long
//   it has been. The last good number looks exactly like a live one.
//   Every character has one place and stays there, so the eye learns
//   where to look.
#ifndef SCREENS_H
#define SCREENS_H

enum Page : uint8_t { PG_OVERVIEW, PG_ENTRY, PG_ALARMS, PG_EVENTS };
Page     page = PG_OVERVIEW;
uint8_t  pageTop = 0;                  // first line shown of a list
uint32_t pageKeyMs = 0;
char     panelNote[21] = "";           // a message on the bottom line
uint32_t panelNoteMs = 0;

const char *const PUMP_TEXT[] = { "STOP", "STRT", "RUN ", "STPG", "FLT " };
const char *const MODE_TEXT[] = { "OFF ", "HAND", "AUTO", "FLT " };

// A number, right justified in a field, so the decimal point never
// moves. Too big for the field: the field fills with '#'.
inline void fieldNumber(char *buf, uint8_t width, double v, uint8_t decimals) {
  char num[16];
  numText(num, sizeof(num), v, decimals);
  uint8_t n = strlen(num);
  for (uint8_t i = 0; i < width; i++) buf[i] = n > width ? '#' : ' ';
  if (n <= width) memcpy(buf + width - n, num, n);
  buf[width] = '\0';
}
inline void panelSay(const char *text) {
  strncpy(panelNote, text, 20);
  panelNote[20] = '\0';
  panelNoteMs = millis();
}
// "2026-12-10T22:15:07Z" -> "22:15:07"
inline void clockShort(uint64_t ms, bool good, char *buf) {
#ifdef CLOCK_H
  char when[21];
  clockFormat(ms, when);
  if (good) { memcpy(buf, when + 11, 8); buf[8] = '\0'; return; }
#endif
  strcpy(buf, "--:--:--");
}

// ------------------------------------------------------------ overview
inline void screenOverview() {
  char line[21], num[8];
  bool old = deviceStale(dev[STATION]);
  if (old) {
    unsigned long age = (millis() - dev[STATION].lastOkMs) / 1000;
    lcdLine(0, "PECAN FLAT   NO DATA");
    lcdLine(1, "LT-100  ----- ft");
    lcdLine(2, "FT-100  ----- gpm");
    if (dev[STATION].ok == 0) snprintf(line, sizeof(line), "RTU-1 NEVER ANSWERED");
    else snprintf(line, sizeof(line), "RTU-1 SILENT %5lu s", age > 99999 ? 99999 : age);
    lcdLine(3, line);
    return;
  }
  uint8_t mode = stn[14] < 4 ? stn[14] : 3;
  snprintf(line, sizeof(line), "PECAN FLAT  %s %s", MODE_TEXT[mode], stn[5] ? "ALM" : "   ");
  lcdLine(0, line);
  // A value the station itself calls bad is shown, and marked.
  fieldNumber(num, 5, tag[T_LT].value, 2);
  snprintf(line, sizeof(line), "LT-100  %s ft %s", num, stn[7] == 192 ? "" : "BAD");
  lcdLine(1, line);
  fieldNumber(num, 5, tag[T_FT].value, 1);
  snprintf(line, sizeof(line), "FT-100  %s gpm %s", num, stn[9] == 192 ? "" : "BAD");
  lcdLine(2, line);
  snprintf(line, sizeof(line), "P101 %s  P102 %s",
           PUMP_TEXT[stn[10] < 5 ? stn[10] : 4], PUMP_TEXT[stn[12] < 5 ? stn[12] : 4]);
  lcdLine(3, line);
}

// ------------------------------------------------------- setpoint entry
#ifdef ENTRY_H
struct Setpoint { uint8_t tagIndex; const char *title; double lo, hi; };
const Setpoint SETPOINT[] = {
  { T_SPLEAD, "LEAD START LEVEL",  0.50, 20.00 },
  { T_SPLAG,  "LAG START LEVEL",   0.50, 20.00 },
  { T_SPSTOP, "STOP LEVEL",        0.50, 20.00 },
};
const uint8_t SETPOINT_N = sizeof(SETPOINT) / sizeof(SETPOINT[0]);
uint8_t spAt = 0;
Entry   entry;
void  (*panelOperator)(const char *what) = nullptr;   // for the journal

inline void screenEntry() {
  char line[21], num[8];
  const Setpoint &s = SETPOINT[spAt];
  snprintf(line, sizeof(line), "SETPOINT %u OF %u", spAt + 1, SETPOINT_N);
  lcdLine(0, line);
  lcdLine(1, s.title);
  if (deviceStale(dev[STATION])) lcdLine(2, "NOW  ----- ft");
  else {
    fieldNumber(num, 5, tag[s.tagIndex].value, 2);
    snprintf(line, sizeof(line), "NOW  %s ft", num);
    lcdLine(2, line);
  }
  if (panelNote[0] && millis() - panelNoteMs < 4000) { lcdLine(3, panelNote); return; }
  panelNote[0] = '\0';
  if (entry.state == EN_CONFIRM) {
    fieldNumber(num, 5, entry.value, 2);
    snprintf(line, sizeof(line), "SET %s ft? #=YES", num);
  } else if (entry.state == EN_EDIT) {
    snprintf(line, sizeof(line), "NEW  %s_", entry.text);
  } else {
    snprintf(line, sizeof(line), "A=NEXT  0-9=CHANGE");
  }
  lcdLine(3, line);
}

inline void entryPageKey(char key) {
  const Setpoint &s = SETPOINT[spAt];
  if (entry.state == EN_IDLE) {
    if (key == 'A') { spAt = (spAt + 1) % SETPOINT_N; return; }
    if (key == 'C') { page = PG_OVERVIEW; return; }
    if ((key >= '0' && key <= '9') || key == '*') entryStart(entry, s.lo, s.hi, 2);
    else return;
  }
  char line[21], a[8], b[8];
  switch (entryKey(entry, key)) {
    case ER_RANGE:
      numText(a, sizeof(a), s.lo, 2);
      numText(b, sizeof(b), s.hi, 2);
      snprintf(line, sizeof(line), "RANGE %s TO %s", a, b);
      panelSay(line);
      break;
    case ER_CANCEL:
      panelSay("CANCELLED");
      break;
    case ER_COMMIT:
      // Checked here for the operator's sake. The station checks it
      // again for its own, and the station has the last word.
      if (deviceStale(dev[STATION]))                     panelSay("NO DATA: NOT SENT");
      else if (!edgeWrite(s.tagIndex, entry.value))      panelSay("BUSY: NOT SENT");
      else {
        panelSay("SENT...");
        if (panelOperator) {
          numText(a, sizeof(a), entry.value, 2);
          snprintf(line, sizeof(line), "%s %s", tag[s.tagIndex].name, a);
          panelOperator(line);
        }
      }
      break;
    default: break;
  }
}
// The station's answer to the write. Hook to edgeWriteDone.
inline void panelWriteDone(uint8_t i, RtuResult r, uint8_t exception) {
  char line[21];
  if (r == RTU_OK)             snprintf(line, sizeof(line), "ACCEPTED");
  else if (r == RTU_EXCEPTION) snprintf(line, sizeof(line), "REFUSED BY RTU-1: %02u", exception);
  else                         snprintf(line, sizeof(line), "NO ANSWER: NOT SENT");
  panelSay(line);
}
#endif

// ------------------------------------------------------- alarm summary
#ifdef ALARMS_H
inline void alarmRow(uint8_t row, const Alarm &a) {
  char line[21];
  snprintf(line, sizeof(line), "%c%u %-7s %s", alarmMark(a), a.priority, a.tag, a.text);
  lcdLine(row, line);
}
inline void screenAlarms() {
  char line[21], when[9];
  uint8_t order[ALARM_N];
  uint8_t n = alarmsSorted(order);
  snprintf(line, sizeof(line), "ALARMS %2u   UNACK %2u", n, alarmsUnacked());
  lcdLine(0, line);
  if (n == 0) {
    lcdLine(1, "NONE");
    lcdLine(2, "");
    lcdLine(3, "C=BACK");
    return;
  }
  if (pageTop >= n) pageTop = n - 1;
  const Alarm &top = alarm[order[pageTop]];
  alarmRow(1, top);
  if (pageTop + 1 < n) alarmRow(2, alarm[order[pageTop + 1]]);
  else                 lcdLine(2, "");
  // The bottom line is about the alarm on line 1.
  clockShort(top.sinceMs, top.timeGood, when);
  bool unseen = top.state != AL_ACKED;
  snprintf(line, sizeof(line), "%s x%-3u %s", when, top.count > 999 ? 999 : top.count,
           unseen ? "#=ACK" : "ACKED");
  lcdLine(3, line);
}
inline void alarmPageKey(char key) {
  uint8_t order[ALARM_N];
  uint8_t n = alarmsSorted(order);
  if (key == 'C') { page = PG_OVERVIEW; return; }
  if (key == 'A' && n) pageTop = (pageTop + 1) % n;
  // One alarm for each press: the one on line 1, which the operator
  // has in front of them. Never the whole list at a stroke.
  if (key == '#' && n) {
    if (pageTop >= n) pageTop = n - 1;
    alarmAck(order[pageTop]);
    pageTop = 0;
  }
}
#endif

// ------------------------------------------------------------- journal
#ifdef EVENTS_H
inline void screenEvents() {
  char line[32], when[9];
  if (eventCount == 0) {
    lcdLine(0, "JOURNAL  EMPTY");
    lcdLine(1, "");
    lcdLine(2, "");
    lcdLine(3, "C=BACK");
    return;
  }
  if (pageTop >= eventCount) pageTop = eventCount - 1;
  const Event &e = eventBack(pageTop);
  snprintf(line, sizeof(line), "JOURNAL %2u OF %2u", pageTop + 1, eventCount);
  lcdLine(0, line);
  clockShort(e.ms, e.timeGood, when);
  snprintf(line, sizeof(line), "%05lu %s", (unsigned long)(e.seq % 100000), when);
  lcdLine(1, line);
  snprintf(line, sizeof(line), "%s", EV_NAME[e.kind]);
  lcdLine(2, line);
  lcdLine(3, e.text);
}
inline void eventPageKey(char key) {
  if (key == 'C') { page = PG_OVERVIEW; return; }
  if (key == 'A' && pageTop + 1 < eventCount) pageTop++;       // older
  if (key == 'B' && pageTop > 0) pageTop--;                    // newer
}
#endif

// ------------------------------------------------------------ the panel
#ifdef KEYPAD_H
inline void panelKey(char key) {
  pageKeyMs = millis();
  switch (page) {
    case PG_OVERVIEW:
#ifdef ENTRY_H
      if (key == 'A') { page = PG_ENTRY; panelNote[0] = '\0'; }
#endif
#ifdef ALARMS_H
      if (key == 'D') { page = PG_ALARMS; pageTop = 0; }
#endif
#ifdef EVENTS_H
      if (key == 'B') { page = PG_EVENTS; pageTop = 0; }
#endif
      break;
#ifdef ENTRY_H
    case PG_ENTRY:  entryPageKey(key); break;
#endif
#ifdef ALARMS_H
    case PG_ALARMS: alarmPageKey(key); break;
#endif
#ifdef EVENTS_H
    case PG_EVENTS: eventPageKey(key); break;
#endif
    default: page = PG_OVERVIEW; break;
  }
}
#endif

// Call every scan, after lcdStep().
inline void panelDraw() {
#ifdef ENTRY_H
  if (entryTick(entry) == ER_TIMEOUT) panelSay("TIMED OUT");
#endif
  // A panel left on another page goes back to the overview by itself.
  if (page != PG_OVERVIEW && millis() - pageKeyMs > 60000) {
#ifdef ENTRY_H
    entryCancel(entry);
#endif
    page = PG_OVERVIEW;
  }
  switch (page) {
#ifdef ENTRY_H
    case PG_ENTRY:  screenEntry();  break;
#endif
#ifdef ALARMS_H
    case PG_ALARMS: screenAlarms(); break;
#endif
#ifdef EVENTS_H
    case PG_EVENTS: screenEvents(); break;
#endif
    default:        screenOverview(); break;
  }
#ifdef ALARMS_H
  // On the overview, the top right corner shows unseen alarms, and
  // flashes. It is the only thing on the panel that moves.
  if (page == PG_OVERVIEW && !deviceStale(dev[STATION])) {
    uint8_t u = alarmsUnacked();
    char corner[4] = "   ";
    if (u && (millis() / 500) % 2) snprintf(corner, sizeof(corner), "*%-2u", u > 99 ? 99 : u);
    else if (!u && alarmsPresent()) strcpy(corner, "ALM");
    lcdAt(0, 17, corner);
  }
#endif
}

#endif
