// p009-dry-contact: one contact, an external pull-up, and the contact
// type that turns a pin level into a meaning.
// 101 Arduino SCADA Projects, Project 9. Board: Uno R3.
// Wiring: 5V - R1 4.7k - node. Node - R2 1k - D4. Node - TB1-3.
//         Contact between TB1-3 and TB1-7 (0 V).
// Console: "no" sets normally open, "nc" sets normally closed.
#include "config.h"
#include "bench.h"

const uint8_t PIN_CONTACT = 4;

bool normallyClosed = false;   // contact type, set from the console
bool lastLevel      = HIGH;

// What the process is doing, from the pin level and the contact type.
bool pointValue(bool pinLevel) {
  bool contactClosed = (pinLevel == LOW);        // pull-up: closed = LOW
  return normallyClosed ? !contactClosed : contactClosed;
}

void show(bool level) {
  Serial.print(F("pin "));       Serial.print(level ? F("HIGH") : F("LOW "));
  Serial.print(F("  contact ")); Serial.print(level ? F("open  ") : F("closed"));
  Serial.print(F("  type "));    Serial.print(normallyClosed ? F("NC") : F("NO"));
  Serial.print(F("  value "));   Serial.println(pointValue(level) ? F("TRUE") : F("false"));
}

void readContact() {                   // 10 ms task
  bool level = digitalRead(PIN_CONTACT);
  if (level != lastLevel) {
    lastLevel = level;
    show(level);
  }
}

Task tasks[] = {
  { 10, 0, readContact },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "no") == 0) { normallyClosed = false; show(lastLevel); return true; }
  if (strcmp(cmd, "nc") == 0) { normallyClosed = true;  show(lastLevel); return true; }
  if (strcmp(cmd, "pt") == 0) { show(lastLevel); return true; }
  return false;
}

void setup() {
  pinMode(PIN_CONTACT, INPUT);         // the pull-up is external
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
