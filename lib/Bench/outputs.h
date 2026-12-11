// outputs.h - discrete outputs for 101 Arduino SCADA Projects.
// Introduced in Project 31. Include after bench.h.
// tools/sync-bench.sh copies this file into every project that uses it.
#ifndef OUTPUTS_H
#define OUTPUTS_H
#include <Arduino.h>

struct DoPoint {
  const char *tag;
  uint8_t     pin;
  uint8_t     tb;          // TB1 terminal number, 0 if none
  bool        activeLow;   // true: a LOW pin turns the output on
  bool        safe;        // state at start-up and on doSafe()
  bool        state;       // present commanded state
};

// Put the commanded state on the pin.
inline void doApply(const DoPoint &p) {
  digitalWrite(p.pin, (p.state != p.activeLow) ? HIGH : LOW);
}

// Off first, then output: no output moves at start-up.
inline void doBegin(DoPoint *p, uint8_t n) {
  for (uint8_t i = 0; i < n; i++) {
    p[i].state = p[i].safe;
    doApply(p[i]);               // write the level while still an input
    pinMode(p[i].pin, OUTPUT);   // now drive it
  }
}

inline void doWrite(DoPoint &p, bool on) {
  p.state = on;
  doApply(p);
}

// Every output to its safe state.
inline void doSafe(DoPoint *p, uint8_t n) {
  for (uint8_t i = 0; i < n; i++) doWrite(p[i], p[i].safe);
}

inline void doList(DoPoint *p, uint8_t n) {
  for (uint8_t i = 0; i < n; i++) {
    Serial.print(F("TB1-"));  Serial.print(p[i].tb);
    Serial.print(F("  D"));   Serial.print(p[i].pin);
    Serial.print(F("  "));    Serial.print(p[i].tag);
    Serial.println(p[i].state ? F("  ON") : F("  off"));
  }
}

// Console: "outs" lists the outputs, "out <tag> <0|1>" sets one.
// Returns true if the line was one of those two commands.
inline bool doCommand(char *cmd, DoPoint *p, uint8_t n) {
  if (strcmp(cmd, "outs") == 0) { doList(p, n); return true; }
  if (strncmp(cmd, "out ", 4) != 0) return false;
  char *tag = cmd + 4;
  char *gap = strchr(tag, ' ');
  if (gap == nullptr || (gap[1] != '0' && gap[1] != '1')) {
    Serial.println(F("usage: out <tag> <0|1>"));
    return true;
  }
  *gap = '\0';
  for (uint8_t i = 0; i < n; i++) {
    if (strcmp(tag, p[i].tag) == 0) {
      doWrite(p[i], gap[1] == '1');
      Serial.print(p[i].tag);
      Serial.println(p[i].state ? F("  ON") : F("  off"));
      return true;
    }
  }
  Serial.println(F("no such output"));
  return true;
}

#endif
