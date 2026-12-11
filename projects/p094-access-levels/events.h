// events.h - a journal: what happened, in order, and when.
// 101 Arduino SCADA Projects, Part VIII. Include after clock.h.
//
// An event is written once and never changed. It carries a number
// that goes up by one each time, so a missing event can be seen to
// be missing, and the time at which it happened here, not the time
// at which somebody else heard about it.
#ifndef EVENTS_H
#define EVENTS_H

#ifndef EVENT_N
#define EVENT_N 48
#endif

enum EvKind : uint8_t { EV_SYSTEM, EV_ALARM, EV_CLEARED, EV_ACK, EV_OPERATOR, EV_RESULT, EV_COMM };
const char *const EV_NAME[] = { "SYSTEM", "ALARM", "CLEARED", "ACK", "OPERATOR", "RESULT", "COMM" };

struct Event {
  uint32_t seq;
  uint64_t ms;               // UTC, or time since power-up if !timeGood
  bool     timeGood;
  EvKind   kind;
  char     text[30];
};

Event    eventRing[EVENT_N];
uint8_t  eventHead = 0, eventCount = 0;
uint32_t eventSeq = 0;
void   (*eventSink)(const Event &e) = nullptr;     // the card, the console

inline void eventAdd(EvKind kind, const char *text) {
  Event &e = eventRing[eventHead];
  e.seq      = ++eventSeq;
  e.ms       = clockNow();
  e.timeGood = clockValid;
  e.kind     = kind;
  strncpy(e.text, text, sizeof(e.text) - 1);
  e.text[sizeof(e.text) - 1] = '\0';
  eventHead = (eventHead + 1) % EVENT_N;
  if (eventCount < EVENT_N) eventCount++;
  if (eventSink) eventSink(e);
}
inline void eventAdd(EvKind kind, const char *a, const char *b) {
  char text[30];
  snprintf(text, sizeof(text), "%s %s", a, b);
  eventAdd(kind, text);
}
// Event n back from the newest: 0 is the newest.
inline const Event &eventBack(uint8_t n) {
  return eventRing[(eventHead + EVENT_N - 1 - n) % EVENT_N];
}

// One line of a CSV file: seq,time,kind,text
inline void eventLine(const Event &e, char *buf, uint8_t size) {
  char when[21];
  if (e.timeGood) clockFormat(e.ms, when);
  else            snprintf(when, sizeof(when), "UP+%lus", (unsigned long)(e.ms / 1000));
  snprintf(buf, size, "%lu,%s,%s,%s", (unsigned long)e.seq, when, EV_NAME[e.kind], e.text);
}

inline void eventsPrint(uint8_t howMany) {
  char line[80];
  if (howMany > eventCount) howMany = eventCount;
  for (int8_t n = howMany - 1; n >= 0; n--) {      // oldest of them first
    eventLine(eventBack(n), line, sizeof(line));
    Serial.println(line);
  }
}

#endif
