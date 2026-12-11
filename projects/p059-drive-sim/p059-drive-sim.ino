// p059-drive-sim: a stand-in for the variable frequency drive of
// pump P-101, as a second Modbus RTU server on the cable. It ramps
// to the reference it is sent, reports what it is doing, and trips
// if the network goes quiet while it is running.
// 101 Arduino SCADA Projects, Project 59. Board: Nano (or Uno R3).
// Wiring: transceiver RO -> A2, DI -> D13, DE and RE -> D11 with
//   10 k to 0 V. 9600 baud, 8N1, address 2.
// HOLDING REGISTERS
//   0 control word: bit 0 run, bit 7 fault reset (on the rising edge)
//   1 speed reference, Hz x 10, 0 to 600
// INPUT REGISTERS
//   0 device type, 2001    1 firmware, 100    2 status word
//   3 output frequency, Hz x 10    4 motor current, A x 10
//   5 fault code (0 none, 1 network lost)    6 heartbeat, seconds
// Status word: bit 0 ready, 1 running, 2 at speed, 3 faulted
// Console: "st".
// Copy bench.h, modbus.h, mbserver.h, and mbrtu.h from lib/Bench.
#include <SoftwareSerial.h>
#include "config.h"
#include "bench.h"
#include "modbus.h"
#include "mbserver.h"
#include "mbrtu.h"

SoftwareSerial rs485(RS485_RX, RS485_TX);
RtuPort port;

const float    RAMP_HZ_S   = 5.0;      // as the drive of Project 40
const float    MIN_HZ      = 20.0;
const uint32_t NET_LOSS_MS = 5000;

uint16_t control = 0, reference = 0;
float    hz = 0.0;
uint8_t  fault = 0;
uint16_t beat = 0;
uint16_t lastFrames = 0;
uint32_t heardMs = 0;

bool running() { return (control & 1) && !fault; }
float target() {
  if (!running()) return 0.0;
  float t = reference / 10.0;
  return t < MIN_HZ ? MIN_HZ : t;
}
uint16_t statusWord() {
  uint16_t w = 0;
  if (!fault)                               w |= 1 << 0;
  if (hz > 0.05)                            w |= 1 << 1;
  if (running() && fabs(hz - target()) < 0.05) w |= 1 << 2;
  if (fault)                                w |= 1 << 3;
  return w;
}

// -------------------------------------------------------- the map
bool mbGetReg(MbTable t, uint16_t a, uint16_t &v) {
  if (t == T_HOLDING) {
    if (a > 1) return false;
    v = a ? reference : control;
    return true;
  }
  if (a > 6) return false;
  float amps = 2.0 + 16.0 * (hz / 60.0) * (hz / 60.0);   // a pump load
  switch (a) {
    case 0:  v = 2001;          break;
    case 1:  v = 100;           break;
    case 2:  v = statusWord();  break;
    case 3:  v = (uint16_t)(hz * 10.0 + 0.5); break;
    case 4:  v = hz > 0.05 ? (uint16_t)(amps * 10.0 + 0.5) : 0; break;
    case 5:  v = fault;         break;
    default: v = beat;          break;
  }
  return true;
}
bool mbGetBit(MbTable, uint16_t, bool &) { return false; }   // no bits

uint16_t stage[2];
void    mbBeginWrite() { stage[0] = control; stage[1] = reference; }
uint8_t mbSetCoil(uint16_t, bool) { return EX_ADDRESS; }
uint8_t mbSetReg(uint16_t a, uint16_t v) {
  if (a > 1) return EX_ADDRESS;
  stage[a] = v;
  return EX_NONE;
}
uint8_t mbCommit() {
  if (stage[1] > 600 || (stage[0] & ~0x0081)) return EX_VALUE;
  bool resetEdge = (stage[0] & 0x80) && !(control & 0x80);
  if (resetEdge && !(stage[0] & 1)) fault = 0;   // reset only when stopped
  control   = stage[0];
  reference = stage[1];
  return EX_NONE;
}

// ------------------------------------------------------ the drive
void drive() {                         // 100 ms task
  if (port.frames != lastFrames) {     // a request for this address
    lastFrames = port.frames;
    heardMs = millis();
  }
  if (running() && millis() - heardMs > NET_LOSS_MS) {
    fault = 1;
    Serial.println(F("FAULT 1 NETWORK LOST"));
  }
  float t = fault ? 0.0 : target();
  float step = RAMP_HZ_S * 0.1;
  if (fault)             hz = 0.0;     // a trip coasts: no ramp
  else if (hz < t)       hz = (t - hz < step) ? t : hz + step;
  else if (hz > t)       hz = (hz - t < step) ? t : hz - step;
  static uint8_t tick = 0;
  if (++tick >= 10) { tick = 0; beat++; }
}

Task tasks[] = { { 100, 0, drive } };

bool appCommand(char *cmd) {
  if (strcmp(cmd, "st") == 0) {
    Serial.print(F("control 0x"));   Serial.print(control, HEX);
    Serial.print(F("  ref "));       Serial.print(reference / 10.0, 1);
    Serial.print(F("  out "));       Serial.print(hz, 1);
    Serial.print(F(" Hz  status 0x")); Serial.print(statusWord(), HEX);
    Serial.print(F("  fault "));     Serial.print(fault);
    Serial.print(F("  requests "));  Serial.println(port.frames);
    return true;
  }
  return false;
}

void setup() {
  rs485.begin(MB_BAUD);
  rtuBegin(port, rs485, RS485_DE, MB_BAUD);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, 1);
  rtuServerPoll(port, MB_ID);
  pollConsole();
  endScan();
}
