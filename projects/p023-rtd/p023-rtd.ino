// p023-rtd: a three-wire PT100 through a MAX31865.
// 101 Arduino SCADA Projects, Project 23. Board: Uno R3.
// Wiring: module VIN 5 V, GND, CLK D13, SDO D12, SDI D11, CS D10.
//   Module jumpers set for three wires. Probe: the two like-colored
//   leads to F+ and RTD+, the odd lead to RTD-.
// Uses only SPI, which comes with every Arduino core. No library.
// D13 is the SPI clock here, so this sketch has no heartbeat LED.
// Console: "pv" prints ohms, degrees F, and quality.
#include "config.h"
#include "bench.h"
#include "analog.h"
#include <SPI.h>

const uint8_t PIN_CS = 10;
const float   R_REF  = 430.0;        // reference resistor on the module
const float   R0     = 100.0;        // PT100: ohms at 0 C
const float   RTD_A = 3.9083e-3, RTD_B = -5.775e-7;   // IEC 60751
const float   OHMS_MIN = 80.0, OHMS_MAX = 176.0;   // -58 F to 392 F

// Config register: bias on, automatic conversion, three wire, 60 Hz.
const uint8_t RTD_CONFIG      = 0x80 | 0x40 | 0x10;
const uint8_t RTD_CLEAR_FAULT = 0x02;
const SPISettings RTD_SPI(1000000, MSBFIRST, SPI_MODE1);

AiPoint AI[] = {
  // tag       TB1  units  inLo  inHi   euLo  euHi     signal is deg C
  { "TT_101",  0,   "F",   0.0,  100.0, 32.0, 212.0 },
};

float   ohms      = 0;
uint8_t faultCode = 0;

uint8_t rtdRead8(uint8_t reg) {
  SPI.beginTransaction(RTD_SPI);
  digitalWrite(PIN_CS, LOW);
  SPI.transfer(reg & 0x7F);            // top bit clear: read
  uint8_t v = SPI.transfer(0);
  digitalWrite(PIN_CS, HIGH);
  SPI.endTransaction();
  return v;
}

void rtdWrite8(uint8_t reg, uint8_t v) {
  SPI.beginTransaction(RTD_SPI);
  digitalWrite(PIN_CS, LOW);
  SPI.transfer(reg | 0x80);            // top bit set: write
  SPI.transfer(v);
  digitalWrite(PIN_CS, HIGH);
  SPI.endTransaction();
}

float rtdOhms(uint16_t code15) {
  return code15 * R_REF / 32768.0;
}

float rtdDegC(float r) {               // valid from 0 C upward
  return (-RTD_A + sqrt(RTD_A * RTD_A - 4 * RTD_B * (1 - r / R0)))
         / (2 * RTD_B);
}

void readRtd() {                       // 100 ms task
  uint16_t word = ((uint16_t)rtdRead8(0x01) << 8) | rtdRead8(0x02);
  bool chipFault = word & 0x0001;      // bottom bit is the fault flag
  ohms = rtdOhms(word >> 1);           // top 15 bits are the ratio
  if (chipFault) {
    faultCode = rtdRead8(0x07);        // keep it for the console
    rtdWrite8(0x00, RTD_CONFIG | RTD_CLEAR_FAULT);
  }
  if (chipFault || ohms < OHMS_MIN || ohms > OHMS_MAX) {
    aiHold(AI[0], 0);
  } else {
    faultCode = 0;
    aiUpdate(AI[0], rtdDegC(ohms));
  }
}

Task tasks[] = {
  { 100, 0, readRtd },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strcmp(cmd, "pv") == 0) {
    Serial.print(AI[0].tag);
    Serial.print(F("  "));         Serial.print(ohms, 2);
    Serial.print(F(" ohm  "));     Serial.print(AI[0].value, 1);
    Serial.print(F(" F  "));       aiPrintQuality(AI[0].quality);
    if (AI[0].quality == Q_BAD) {
      Serial.print(F("  fault 0x")); Serial.print(faultCode, HEX);
    }
    Serial.println();
    return true;
  }
  return false;
}

void setup() {
  pinMode(PIN_CS, OUTPUT);
  digitalWrite(PIN_CS, HIGH);
  SPI.begin();
  rtdWrite8(0x00, RTD_CONFIG | RTD_CLEAR_FAULT);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  pollConsole();
  endScan();
}
