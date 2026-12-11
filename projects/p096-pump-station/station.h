// station.h - the Pecan Flat bench as wired for Part V: I/O list
// revision E. One place for the point tables, so every control sketch
// reads the same station. Include last, after logic.h.
//
// Discrete inputs
//   P101_RUN  A3  TB1-1   24 V through an opto channel, from TB1-13
//   P102_RUN  D3  TB1-2   24 V through an opto channel, from TB1-14
//   LSH_100   D4  TB1-3   high float, contact opens on high level
//   LSL_100   D5  TB1-4   low float, contact opens on low level
//   HS_100    D6  TB1-5   selector HAND contact
//   HS_100    D7  TB1-6   selector AUTO contact
//   ES_100    A1  -       output power present, through an opto channel
// Discrete outputs (relay module, active low)
//   P101_START D8 TB1-13,  P102_START D9 TB1-14,  XA_100 D10 TB1-15
// Analog inputs (ADS1115, 100 ohm shunts)
//   LT_100 channel 0 TB1-9,  FT_100 channel 1 TB1-10
// Other pins: D2 FQ_100 pulse, D11 test pulse output, D12 proof of
//   life for KH, D13 heartbeat, A0 24 V bus monitor.
#ifndef STATION_H
#define STATION_H
#include <Arduino.h>

enum { I_P101_RUN, I_P102_RUN, I_LSH, I_LSL, I_HAND, I_AUTO, I_ES };
DiPoint DI[] = {
  // tag          pin  TB1  activeLow  pullup
  { "P101_RUN",   A3,  1,   true,      true },
  { "P102_RUN",   3,   2,   true,      true },
  { "LSH_100",    4,   3,   false,     true },   // open circuit = TRUE
  { "LSL_100",    5,   4,   false,     true },   // open circuit = TRUE
  { "HS_HAND",    6,   5,   true,      true },
  { "HS_AUTO",    7,   6,   true,      true },
  { "ES_100",     A1,  0,   true,      true },   // TRUE = power present
};
const uint8_t DI_N = sizeof(DI) / sizeof(DI[0]);

enum { O_P101, O_P102, O_ALARM };
DoPoint DO[] = {
  // tag            pin  TB1  activeLow  safe
  { "P101_START",   8,   13,  true,      false },
  { "P102_START",   9,   14,  true,      false },
  { "XA_100",       10,  15,  true,      false },
};
const uint8_t DO_N = sizeof(DO) / sizeof(DO[0]);

enum { LT, FT };
AiPoint AI[] = {
  // tag       TB1  units   inLo  inHi  euLo  euHi     signal is mA
  { "LT_100",  9,   "ft",   4.0,  20.0, 0.0,  20.0  },
  { "FT_100",  10,  "gpm",  4.0,  20.0, 0.0,  500.0 },
};
const uint8_t AI_N = sizeof(AI) / sizeof(AI[0]);
LoopMon loopMon[2] = { { LOOP_COMM, LOOP_COMM, 0 }, { LOOP_COMM, LOOP_COMM, 0 } };

const float   STATION_SHUNT = 100.0;
const uint8_t PIN_ALIVE     = 12;
const uint8_t PIN_PULSE_OUT = 11;
bool stationPulse = false;

inline void stationBegin() {
  doBegin(DO, DO_N);                   // outputs first, in their safe state
  diBegin(DI, DI_N);
  adsBegin();
  pinMode(PIN_ALIVE, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);
}

// 5 ms task, last in the table. KH stays in only while this runs.
inline void stationAlive() {
  stationPulse = !stationPulse;
  digitalWrite(PIN_ALIVE, stationPulse);
}

// 10 ms task: discrete inputs and the converter.
inline void stationInputs() {
  diScan(DI, DI_N);
  adsScan();
}

// Call at the top of the 100 ms control task: both loops, with quality.
inline void stationAnalogs() {
  for (uint8_t i = 0; i < AI_N; i++) {
    float mA = adsOk ? adsLoop_mA(i, STATION_SHUNT) : 0.0;
    LoopState now = loopCheck(mA, adsOk);
    LoopState s   = loopDebounce(loopMon[i], now);
    uint8_t   q   = loopQuality(s);
    if (q != Q_BAD && loopQuality(now) != Q_BAD) aiUpdate(AI[i], mA, q);
    else if (q == Q_BAD)                         aiHold(AI[i], mA);
  }
  digitalWrite(LED_BUILTIN, (millis() / 500) % 2);   // heartbeat
}

inline bool aiGood(uint8_t i) {
  return AI[i].quality != Q_BAD;
}

// The selector, decoded as in Project 16.
enum Mode : uint8_t { MODE_OFF, MODE_HAND, MODE_AUTO, MODE_FAULT };
inline Mode stationMode() {
  bool hand = DI[I_HAND].state, automatic = DI[I_AUTO].state;
  if (hand && automatic) return MODE_FAULT;
  if (hand)              return MODE_HAND;
  if (automatic)         return MODE_AUTO;
  return MODE_OFF;
}

inline void stationPrintLevel() {
  Serial.print(F("LT_100 "));  Serial.print(AI[LT].value, 1);
  Serial.print(F(" ft "));     loopPrint(loopMon[LT].state);
  Serial.println();
}

#endif
