// p018-shift-in: eight contacts read through a 74HC165 on three pins.
// 101 Arduino SCADA Projects, Project 18. Board: Uno R3.
// Wiring: 74HC165 pin 1 (PL) - D12, pin 2 (CP) - D11, pin 9 (Q7) - D7,
//         pin 15 (CE) and pin 10 (DS) - GND, pin 16 - 5V, pin 8 - GND,
//         0.1 uF across pins 16 and 8.
//         Inputs D0..D7 on pins 11,12,13,14,3,4,5,6, each with 10k to
//         5 V and a contact to 0 V.
// Console: "di8" prints the image.
#include "config.h"
#include "bench.h"

const uint8_t PIN_LOAD  = 12;          // PL, active low
const uint8_t PIN_CLOCK = 11;          // CP
const uint8_t PIN_DATA  = 7;           // Q7
const uint8_t STABLE    = 3;

uint8_t image     = 0;                 // debounced, bit n = input n closed
uint8_t candidate = 0;
uint8_t agree     = 0;

// One snapshot of all eight inputs. Bit n set = contact n closed.
uint8_t readModule() {
  digitalWrite(PIN_LOAD, LOW);         // freeze all eight at once
  delayMicroseconds(5);
  digitalWrite(PIN_LOAD, HIGH);
  uint8_t raw = 0;
  for (int8_t bit = 7; bit >= 0; bit--) {
    if (digitalRead(PIN_DATA)) raw |= (1 << bit);   // D7 comes out first
    digitalWrite(PIN_CLOCK, HIGH);
    digitalWrite(PIN_CLOCK, LOW);
  }
  return ~raw;                         // pull-ups: closed reads 0
}

void printImage() {
  Serial.print(F("image "));
  for (int8_t bit = 7; bit >= 0; bit--) Serial.print((image >> bit) & 1);
  Serial.println();
}

void scanModule() {                    // 10 ms task
  uint8_t now = readModule();
  if (now == image) { agree = 0; return; }
  if (now != candidate) { candidate = now; agree = 1; return; }
  if (++agree >= STABLE) {
    image = now;
    agree = 0;
    Serial.print(millis());  Serial.print(F("  "));
    printImage();
  }
}

Task tasks[] = {
  { 10, 0, scanModule },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "di8") == 0) { printImage(); return true; }
  return false;
}

void setup() {
  pinMode(PIN_LOAD, OUTPUT);
  pinMode(PIN_CLOCK, OUTPUT);
  pinMode(PIN_DATA, INPUT);
  digitalWrite(PIN_LOAD, HIGH);
  digitalWrite(PIN_CLOCK, LOW);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
