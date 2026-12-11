// p063-sniffer: listens to a Modbus RTU cable and prints every frame
// with the time since the one before, whether its CRC is good, and
// what it says. It never transmits: its driver is wired off.
// 101 Arduino SCADA Projects, Project 63. Board: ESP32.
// The transceiver runs on 5 V and the ESP32 is a 3.3 V part: RO goes
// through the divider of Project 6. See config.h.
// Console: "st" counters; "hex 0" hide the bytes, "hex 1" show them.
// Copy bench.h and modbus.h from lib/Bench.
#include "config.h"
#include "bench.h"
#include "modbus.h"

// The port hands bytes over in groups, a little after they arrive, so
// the gap is judged a little short of 3.5 characters.
const uint32_t GAP_US = 2500;
uint8_t  buf[260];
uint16_t len = 0;
uint32_t lastUs = 0, prevEndUs = 0;
bool     showHex = true;
uint32_t frames = 0, badCrc = 0, requests = 0, replies = 0, refusals = 0;

// The last request seen, so that the next frame can be recognised as
// its answer.
bool    pending = false;
uint8_t openId = 0, openFc = 0;

void describe() {
  uint8_t id = buf[0], fc = buf[1] & 0x7F;
  bool answer = pending && id == openId && fc == openFc;
  if (answer) {
    pending = false;
    if (buf[1] & 0x80) {
      refusals++;
      Serial.print(F("REFUSED  id "));  Serial.print(id);
      Serial.print(F("  fn "));         Serial.print(fc);
      Serial.print(F("  "));
      mbPrintException(buf[2]);
    } else {
      replies++;
      Serial.print(F("REPLY    id "));  Serial.print(id);
      Serial.print(F("  fn "));         Serial.print(fc);
      if (fc <= 4) { Serial.print(F("  data bytes ")); Serial.print(buf[2]); }
    }
  } else {
    requests++;
    pending = (id != 0);                          // a broadcast gets no answer
    openId = id;
    openFc = fc;
    Serial.print(F("REQUEST  id "));  Serial.print(id);
    Serial.print(F("  fn "));         Serial.print(fc);
    if (len >= 8) {
      Serial.print(F("  address "));  Serial.print(be16(buf + 2));
      Serial.print(fc == 5 || fc == 6 ? F("  value ") : F("  count "));
      Serial.print(be16(buf + 4));
    }
  }
}

void frame() {
  frames++;
  Serial.print('+');
  Serial.print((lastUs - prevEndUs) / 1000.0, 1);
  Serial.print(F(" ms  "));
  prevEndUs = lastUs;
  bool good = len >= 4
              && mbCrc(buf, len - 2) == (buf[len - 2] | (uint16_t)buf[len - 1] << 8);
  if (good) {
    describe();
  } else {
    badCrc++;
    pending = false;
    Serial.print(F("BAD CRC  "));
    Serial.print(len);
    Serial.print(F(" bytes"));
  }
  if (showHex) {
    Serial.print(F("   | "));
    mbHex(buf, len > 20 ? 20 : len);
    if (len > 20) Serial.print(F("..."));
  }
  Serial.println();
}

void listen() {
  while (Serial2.available()) {
    uint8_t c = Serial2.read();
    if (len < sizeof(buf)) buf[len++] = c;
    lastUs = micros();
  }
  if (len > 0 && micros() - lastUs >= GAP_US) {
    frame();
    len = 0;
  }
}

bool appCommand(char *cmd) {
  if (strcmp(cmd, "st") == 0) {
    Serial.print(F("frames "));      Serial.print(frames);
    Serial.print(F("  requests "));  Serial.print(requests);
    Serial.print(F("  replies "));   Serial.print(replies);
    Serial.print(F("  refused "));   Serial.print(refusals);
    Serial.print(F("  bad crc "));   Serial.println(badCrc);
    return true;
  }
  if (strncmp(cmd, "hex ", 4) == 0) { showHex = atoi(cmd + 4); return true; }
  return false;
}

void setup() {
  Serial2.begin(MB_BAUD, SERIAL_8N1, SNIFF_RX, SNIFF_TX);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  listen();
  pollConsole();
}
