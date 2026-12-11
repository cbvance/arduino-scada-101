// alarms.h - the alarms of Pecan Flat as an operator should see them:
// a list, with a state for each that depends on two things, whether
// the condition is present and whether a person has seen it.
// 101 Arduino SCADA Projects, Part VIII. Include after edge.h and
// clock.h.
//
//                  condition present     condition gone
//   not yet seen   UNACK                 CLEARED, UNACK
//   seen           ACKED                 (off the list)
//
// An alarm leaves the list only when it is both gone and seen. One
// that came and went while nobody was looking stays until somebody
// looks.
#ifndef ALARMS_H
#define ALARMS_H

enum AlState : uint8_t { AL_NORMAL, AL_UNACK, AL_ACKED, AL_CLEARED_UNACK };
enum AlWhat  : uint8_t { AW_ACTIVE, AW_CLEARED, AW_ACKED };

struct Alarm {
  const char *tag;           // the instrument or the equipment
  const char *text;          // what is wrong: 9 characters, to fit the LCD
  uint8_t     priority;      // 1 act now, 2 act soon, 3 be aware
  AlState     state;
  bool        present;
  uint64_t    sinceMs;       // when it last became present
  bool        timeGood;      // false: the clock was not set then
  uint16_t    count;         // times it has become present
};

enum { A_LSH, A_LAH, A_LAL, A_P101, A_P102, A_BACKUP, A_LTBAD, A_RTU,
       A_SCADA, A_VFDFLT, A_VFD, ALARM_N };
Alarm alarm[ALARM_N] = {
  // tag        text               priority
  { "LSH-100", "HI FLOAT",         1 },
  { "LAH-100", "HI LEVEL",         2 },
  { "LAL-100", "LO LEVEL",         2 },
  { "P-101",   "FAULT",            2 },
  { "P-102",   "FAULT",            2 },
  { "LIC-100", "ON FLOATS",        2 },
  { "LT-100",  "BAD VALUE",        2 },
  { "RTU-1",   "NO ANSWER",        1 },
  { "RTU-1",   "NO SCADA",         3 },
  { "VFD-101", "FAULT",            2 },
  { "VFD-101", "NO ANSWER",        3 },
};

void (*alarmEvent)(uint8_t i, AlWhat what) = nullptr;
uint16_t alarmChanges = 0;

inline void alarmSet(uint8_t i, bool present) {
  Alarm &a = alarm[i];
  if (present == a.present) return;
  a.present = present;
  alarmChanges++;
  if (present) {
    a.sinceMs  = clockNow();
    a.timeGood = clockValid;
    a.count++;
    // Back again before the last visit was seen: still one line,
    // still unseen. Back again after being seen: unseen once more.
    a.state = AL_UNACK;
    if (alarmEvent) alarmEvent(i, AW_ACTIVE);
  } else {
    a.state = (a.state == AL_ACKED) ? AL_NORMAL : AL_CLEARED_UNACK;
    if (alarmEvent) alarmEvent(i, AW_CLEARED);
  }
}

// Call after every pass. The station's own alarms are read from its
// alarm word. While the station is not answering they are left as
// they were: nothing is known, so nothing is changed.
inline void alarmsEval() {
  bool stnStale = deviceStale(dev[STATION]);
  bool drvStale = deviceStale(dev[DRIVE]);
  alarmSet(A_RTU, stnStale);
  alarmSet(A_VFD, drvStale);
  if (!drvStale) alarmSet(A_VFDFLT, drv[5] != 0);
  if (stnStale) return;
  uint16_t w = stn[5];
  alarmSet(A_LAH,    w & (1 << 0));
  alarmSet(A_LAL,    w & (1 << 1));
  alarmSet(A_P101,   w & (1 << 2));
  alarmSet(A_P102,   w & (1 << 3));
  alarmSet(A_BACKUP, w & (1 << 4));
  alarmSet(A_LSH,    w & (1 << 5));
  alarmSet(A_SCADA,  w & (1 << 6));
  alarmSet(A_LTBAD,  stn[7] != 192);
}

inline bool alarmAck(uint8_t i) {
  Alarm &a = alarm[i];
  if (a.state == AL_UNACK)              a.state = AL_ACKED;
  else if (a.state == AL_CLEARED_UNACK) a.state = AL_NORMAL;
  else return false;
  alarmChanges++;
  if (alarmEvent) alarmEvent(i, AW_ACKED);
  return true;
}
inline uint8_t alarmAckAll() {
  uint8_t n = 0;
  for (uint8_t i = 0; i < ALARM_N; i++) if (alarmAck(i)) n++;
  return n;
}

inline uint8_t alarmsListed() {
  uint8_t n = 0;
  for (uint8_t i = 0; i < ALARM_N; i++) if (alarm[i].state != AL_NORMAL) n++;
  return n;
}
inline uint8_t alarmsUnacked() {
  uint8_t n = 0;
  for (uint8_t i = 0; i < ALARM_N; i++)
    if (alarm[i].state == AL_UNACK || alarm[i].state == AL_CLEARED_UNACK) n++;
  return n;
}
inline uint8_t alarmsPresent() {
  uint8_t n = 0;
  for (uint8_t i = 0; i < ALARM_N; i++) if (alarm[i].present) n++;
  return n;
}

// The order of the list: unseen before seen, then by priority, then
// the newest first. Fills order[] and returns how many are listed.
inline bool alarmBefore(const Alarm &a, const Alarm &b) {
  bool ua = a.state != AL_ACKED, ub = b.state != AL_ACKED;
  if (ua != ub) return ua;
  if (a.priority != b.priority) return a.priority < b.priority;
  return a.sinceMs > b.sinceMs;
}
inline uint8_t alarmsSorted(uint8_t *order) {
  uint8_t n = 0;
  for (uint8_t i = 0; i < ALARM_N; i++) {
    if (alarm[i].state == AL_NORMAL) continue;
    uint8_t at = n++;
    while (at > 0 && alarmBefore(alarm[i], alarm[order[at - 1]])) {
      order[at] = order[at - 1];
      at--;
    }
    order[at] = i;
  }
  return n;
}

// One character for the state, for a narrow screen.
inline char alarmMark(const Alarm &a) {
  return a.state == AL_UNACK ? '*' : a.state == AL_CLEARED_UNACK ? '-' : ' ';
}
inline const char *alarmStateName(const Alarm &a) {
  switch (a.state) {
    case AL_UNACK:         return "UNACK";
    case AL_ACKED:         return "ACKED";
    case AL_CLEARED_UNACK: return "CLEARED, UNACK";
    default:               return "normal";
  }
}

inline void alarmsPrint() {
  uint8_t order[ALARM_N];
  uint8_t n = alarmsSorted(order);
  Serial.print(F("alarms listed ")); Serial.print(n);
  Serial.print(F("  unacked "));     Serial.println(alarmsUnacked());
  char when[21];
  for (uint8_t k = 0; k < n; k++) {
    const Alarm &a = alarm[order[k]];
    clockFormat(a.sinceMs, when);
    Serial.print(a.priority);        Serial.print(' ');
    Serial.print(a.timeGood ? when : "time not set");
    Serial.print(' ');               Serial.print(a.tag);
    Serial.print(' ');               Serial.print(a.text);
    Serial.print(F("  "));           Serial.print(alarmStateName(a));
    Serial.print(F("  x"));          Serial.println(a.count);
  }
}

#endif
