// p024-thermocouple: a type K thermocouple through a MAX31855.
// 101 Arduino SCADA Projects, Project 24. Board: Uno R3.
// Wiring: module VIN 5 V, GND, CLK D13, DO D12, CS D10.
//   Type K: yellow is positive, red is negative.
// Uses only SPI, which comes with every Arduino core. No library.
// D13 is the SPI clock here, so this sketch has no heartbeat LED.
// Console: "pv" prints the tip and the cold junction in degrees F.
#include "config.h"
#include "bench.h"
#include "analog.h"
#include <SPI.h>

const uint8_t PIN_CS = 10;
const SPISettings TC_SPI(1000000, MSBFIRST, SPI_MODE0);

enum { TIP, COLD };
AiPoint AI[] = {
  // tag         TB1  units  inLo  inHi   euLo  euHi     signal is deg C
  { "TT_200",    0,   "F",   0.0,  100.0, 32.0, 212.0 },
  { "TT_200CJ",  0,   "F",   0.0,  100.0, 32.0, 212.0 },
};

uint8_t fault = 0;                     // bit 0 open, 1 short low, 2 short high

uint32_t readWord() {
  uint32_t v = 0;
  SPI.beginTransaction(TC_SPI);
  digitalWrite(PIN_CS, LOW);
  for (uint8_t i = 0; i < 4; i++) v = (v << 8) | SPI.transfer(0);
  digitalWrite(PIN_CS, HIGH);
  SPI.endTransaction();
  return v;
}

void readTc() {                        // 100 ms task
  uint32_t v = readWord();
  fault = v & 0x07;                    // open, short low, short high
  float tipC = ((int32_t)v >> 18) * 0.25;      // top 14 bits, signed
  int16_t cj = (v >> 4) & 0x0FFF;      // next 12 bits
  if (cj & 0x0800) cj -= 4096;         // signed
  float coldC = cj * 0.0625;
  aiUpdate(AI[COLD], coldC);
  if (fault) aiHold(AI[TIP], 0);
  else       aiUpdate(AI[TIP], tipC);
}

Task tasks[] = {
  { 100, 0, readTc },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "pv") == 0) {
    Serial.print(AI[TIP].tag);
    Serial.print(F("  tip "));     Serial.print(AI[TIP].value, 1);
    Serial.print(F(" F  cold "));  Serial.print(AI[COLD].value, 1);
    Serial.print(F(" F  "));
    if      (fault & 0x01) Serial.println(F("BAD OPEN"));
    else if (fault & 0x02) Serial.println(F("BAD SHORT TO GND"));
    else if (fault & 0x04) Serial.println(F("BAD SHORT TO VCC"));
    else                   Serial.println(F("GOOD"));
    return true;
  }
  return false;
}

void setup() {
  pinMode(PIN_CS, OUTPUT);
  digitalWrite(PIN_CS, HIGH);
  SPI.begin();
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
