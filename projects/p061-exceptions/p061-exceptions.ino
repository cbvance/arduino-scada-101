// p061-exceptions: an automatic test of how the station refuses. It
// sends seventeen requests, most of them wrong on purpose, and checks
// each answer against the answer the specification requires.
// 101 Arduino SCADA Projects, Project 61. Board: Uno R4 WiFi.
// The station runs p057-rtu-server, fresh from a reset, selector in
// AUTO for "run".
// Console: "run" the main list; "hand" one test to run with the
//   selector in HAND; "auto" the same request with it in AUTO.
// Copy bench.h, modbus.h, and mbrtu.h from lib/Bench.
#include "config.h"
#include "bench.h"
#include "modbus.h"
#include "mbrtu.h"

RtuPort   port;
RtuClient client = { &port, 300, RTU_IDLE };

enum Expect : uint8_t { X_OK, X_REFUSED, X_SILENCE, X_VALUE };
struct Test {
  const char *what;
  uint8_t     id, len;
  uint8_t     pdu[12];
  Expect      expect;
  uint16_t    arg;           // exception code, or the value expected
  bool        spoil;         // send a wrong CRC
};

const Test tests[] = {
  { "read all 30 input registers",    1, 5, { 0x04, 0, 0, 0, 30 },           X_OK,      0,   false },
  { "function 43, not supported",     1, 4, { 0x2B, 0x0E, 0x01, 0x00 },      X_REFUSED, 1,   false },
  { "input register 30, not there",   1, 5, { 0x04, 0, 30, 0, 1 },           X_REFUSED, 2,   false },
  { "read that runs off the end",     1, 5, { 0x04, 0, 28, 0, 3 },           X_REFUSED, 2,   false },
  { "count of zero",                  1, 5, { 0x04, 0, 0, 0, 0 },            X_REFUSED, 3,   false },
  { "count above the server limit",   1, 5, { 0x04, 0, 0, 0, 33 },           X_REFUSED, 3,   false },
  { "coil value not FF00 or 0000",    1, 5, { 0x05, 0, 1, 0x12, 0x34 },      X_REFUSED, 3,   false },
  { "speed below 20.0 Hz",            1, 5, { 0x06, 0, 5, 0, 100 },          X_REFUSED, 3,   false },
  { "byte count that does not match", 1, 10, { 0x10, 0, 0, 0, 2, 3, 3, 0x20, 3, 0xE8 },
                                                                             X_REFUSED, 3,   false },
  { "three levels, out of order",     1, 12, { 0x10, 0, 0, 0, 3, 6, 0x03, 0x84, 0x03, 0xE8, 0x03, 0xB6 },
                                                                             X_REFUSED, 3,   false },
  { "and none of the three changed",  1, 5, { 0x03, 0, 0, 0, 1 },            X_VALUE,   800, false },
  { "holding register 8, not there",  1, 5, { 0x06, 0, 8, 0, 1 },            X_REFUSED, 2,   false },
  { "wrong CRC: no answer at all",    1, 5, { 0x04, 0, 0, 0, 1 },            X_SILENCE, 0,   true  },
  { "address 9: nobody home",         9, 5, { 0x04, 0, 0, 0, 1 },            X_SILENCE, 0,   false },
  { "broadcast: obeyed, not answered", 0, 5, { 0x06, 0, 5, 0x01, 0xF4 },     X_OK,      0,   false },
  { "and the broadcast took effect",  1, 5, { 0x03, 0, 5, 0, 1 },            X_VALUE,   500, false },
  { "put the speed back",             1, 5, { 0x06, 0, 5, 0x01, 0xC2 },      X_OK,      0,   false },
};
const uint8_t TEST_N = sizeof(tests) / sizeof(tests[0]);

const Test handTest = { "out of service, selector in HAND", 1, 5, { 0x05, 0, 1, 0xFF, 0x00 }, X_REFUSED, 4, false };
const Test autoTest = { "out of service, selector in AUTO", 1, 5, { 0x05, 0, 1, 0xFF, 0x00 }, X_OK,      0, false };
const Test undoTest = { "back in service",                  1, 5, { 0x05, 0, 1, 0x00, 0x00 }, X_OK,      0, false };

const Test *queue[TEST_N];
uint8_t  queued = 0, at = 0, passed = 0;
bool     active = false;
uint32_t idleMs = 0;

void start(const Test &t) {
  port.spoilCrc = t.spoil;
  rtuRequest(client, t.id, t.pdu, t.len);
  port.spoilCrc = false;
  active = true;
}

bool verdict(const Test &t, RtuResult r) {
  switch (t.expect) {
    case X_OK:      return r == RTU_OK;
    case X_REFUSED: return r == RTU_EXCEPTION && client.exception == t.arg;
    case X_SILENCE: return r == RTU_TIMEOUT;
    default:        return r == RTU_OK && be16(client.reply() + 2) == t.arg;
  }
}

void runner() {
  if (at >= queued) return;
  const Test &t = *queue[at];
  if (!active) {
    if (millis() - idleMs >= 50) start(t);
    return;
  }
  RtuResult r = rtuClientPoll(client);
  if (r == RTU_WAIT) return;
  bool pass = verdict(t, r);
  if (pass) passed++;
  Serial.print(pass ? F("PASS  ") : F("FAIL  "));
  if (at + 1 < 10) Serial.print('0');
  Serial.print(at + 1);
  Serial.print(F("  "));
  Serial.print(t.what);
  Serial.print(F("  -> "));
  rtuPrintResult(client);
  Serial.println();
  client.state = RTU_IDLE;
  active = false;
  idleMs = millis();
  if (++at >= queued) {
    Serial.print(passed);
    Serial.print(F(" of "));
    Serial.print(queued);
    Serial.println(passed == queued ? F(" passed") : F(" passed: FAILED"));
    Serial.print(F("> "));
  }
}

void load(const Test *one, const Test *two) {
  queued = 0;
  if (one) {
    queue[queued++] = one;
    if (two) queue[queued++] = two;
  } else {
    for (uint8_t i = 0; i < TEST_N; i++) queue[queued++] = &tests[i];
  }
  at = 0;
  passed = 0;
}

bool appCommand(char *cmd) {
  if (at < queued) return true;                // a run is under way
  if (strcmp(cmd, "run") == 0)  { load(nullptr, nullptr);       return true; }
  if (strcmp(cmd, "hand") == 0) { load(&handTest, nullptr);     return true; }
  if (strcmp(cmd, "auto") == 0) { load(&autoTest, &undoTest);   return true; }
  return false;
}

void setup() {
  Serial1.begin(MB_BAUD);
  rtuBegin(port, Serial1, RS485_DE, MB_BAUD);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runner();
  pollConsole();
}
