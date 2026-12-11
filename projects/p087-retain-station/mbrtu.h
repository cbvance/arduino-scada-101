// mbrtu.h - Modbus RTU on an RS-485 transceiver: framing by silence,
// the CRC, the direction pin, a server, and a client that never waits.
// Explained in Projects 55, 57, and 58. Include after modbus.h, and
// after mbserver.h in a sketch that is a server.
//
// The port can be any Stream: a hardware port (Serial1 on the Uno R4
// WiFi, Serial2 on the ESP32) or SoftwareSerial on an Uno R3 or Nano.
// The transceiver's DE and RE pins are tied together and driven by
// one output: HIGH to send, LOW to listen.
#ifndef MBRTU_H
#define MBRTU_H

struct RtuPort {
  Stream  *io;
  uint8_t  dePin;
  uint32_t charUs;           // time on the wire for one character
  uint32_t gapUs;            // silence that ends a frame: 3.5 characters
  uint8_t  buf[MB_ADU_MAX];
  uint16_t len;
  uint32_t lastUs;           // when the last byte arrived
  bool     sending;
  uint32_t sendUs, sendFor;
  // counters, for the console and for the diagnostics registers
  uint16_t frames, crcErrors, forOthers, replies, refusals, overruns;
  bool     spoilCrc;         // test only: send a wrong CRC (Project 61)
};

// bits is the character length on the wire: 10 for 8N1, 11 for 8E1.
inline void rtuBegin(RtuPort &p, Stream &io, uint8_t dePin, uint32_t baud,
                     uint8_t bits = 10) {
  p.io     = &io;
  p.dePin  = dePin;
  p.charUs = bits * 1000000UL / baud;
  p.gapUs  = p.charUs * 7 / 2;                 // 3.5 characters
  if (p.gapUs < 1750) p.gapUs = 1750;          // the floor above 19200 baud
  p.len = 0;
  p.sending = false;
  p.spoilCrc = false;
  p.frames = p.crcErrors = p.forOthers = p.replies = p.refusals = p.overruns = 0;
  digitalWrite(dePin, LOW);                    // listen
  pinMode(dePin, OUTPUT);
}

// True while a frame is still going out. Releases the line when the
// last stop bit has had time to leave.
inline bool rtuBusy(RtuPort &p) {
  if (!p.sending) return false;
  if (micros() - p.sendUs < p.sendFor) return true;
  digitalWrite(p.dePin, LOW);
  p.sending = false;
  p.len = 0;
  while (p.io->available()) p.io->read();      // anything heard while sending
  return false;
}

// Sends buf[0..n-1] with the CRC added. Does not wait on a hardware
// port. On SoftwareSerial the write itself takes the whole frame time.
inline void rtuSend(RtuPort &p, uint16_t n) {
  uint16_t crc = mbCrc(p.buf, n);
  if (p.spoilCrc) crc ^= 0x0001;
  p.buf[n++] = crc & 0xFF;                     // low byte first
  p.buf[n++] = crc >> 8;
  digitalWrite(p.dePin, HIGH);
  p.sendUs  = micros();
  p.io->write(p.buf, n);
  p.sendFor = n * p.charUs + p.charUs / 2;
  p.sending = true;
}

// Collects bytes. True once the line has been silent for 3.5
// characters after at least one byte: buf[0..len-1] is then a frame.
inline bool rtuReceive(RtuPort &p) {
  while (p.io->available()) {
    uint8_t c = p.io->read();
    if (p.len < sizeof(p.buf)) p.buf[p.len++] = c;
    else                       p.overruns++;
    p.lastUs = micros();
  }
  return p.len > 0 && micros() - p.lastUs >= p.gapUs;
}

inline bool rtuCrcGood(const RtuPort &p) {
  if (p.len < 4) return false;
  uint16_t got = p.buf[p.len - 2] | ((uint16_t)p.buf[p.len - 1] << 8);
  return mbCrc(p.buf, p.len - 2) == got;
}

// -------------------------------------------------------------- server
#ifdef MBSERVER_H
// Call every scan. Answers requests addressed to id. Address 0 is the
// broadcast: the request is carried out and nothing is sent back.
inline void rtuServerPoll(RtuPort &p, uint8_t id) {
  if (rtuBusy(p) || !rtuReceive(p)) return;
  bool good = rtuCrcGood(p);
  uint16_t n = p.len;
  p.len = 0;
  if (!good)                           { p.crcErrors++; return; }
  if (p.buf[0] != id && p.buf[0] != 0) { p.forOthers++; return; }
  p.frames++;
  uint16_t m = mbServe(p.buf + 1, n - 3);
  if (p.buf[0] == 0) return;
  if (p.buf[1] & 0x80) p.refusals++;
  else                 p.replies++;
  rtuSend(p, m + 1);
}
#endif

// -------------------------------------------------------------- client
enum RtuResult : uint8_t {
  RTU_IDLE, RTU_WAIT, RTU_OK, RTU_TIMEOUT, RTU_BAD_CRC, RTU_BAD_REPLY, RTU_EXCEPTION
};

struct RtuClient {
  RtuPort  *port;
  uint16_t  timeoutMs;
  RtuResult state;
  uint8_t   id, fc, exception;
  uint16_t  replyLen;        // length of the reply PDU
  uint16_t  rawLen;          // bytes received, whatever they were
  uint32_t  sentMs;
  uint32_t  tookMs;          // how long the reply took
  uint8_t  *reply() { return port->buf + 1; }      // the reply PDU
};

// Starts one transaction. The answer comes from rtuClientPoll.
inline void rtuRequest(RtuClient &c, uint8_t id, const uint8_t *pdu, uint16_t n) {
  RtuPort &p = *c.port;
  while (p.io->available()) p.io->read();      // nothing stale
  p.buf[0] = id;
  memcpy(p.buf + 1, pdu, n);
  rtuSend(p, n + 1);
  c.id     = id;
  c.fc     = pdu[0];
  c.sentMs = millis();
  c.state  = RTU_WAIT;
}

// Call every scan. Returns RTU_WAIT until the transaction has ended
// one way or another, then the result, until the next rtuRequest.
inline RtuResult rtuClientPoll(RtuClient &c) {
  RtuPort &p = *c.port;
  if (c.state != RTU_WAIT) return c.state;
  if (rtuBusy(p))          return RTU_WAIT;
  c.tookMs = millis() - c.sentMs;
  c.rawLen = 0;
  if (rtuReceive(p)) {
    c.rawLen = p.len;
    if (!rtuCrcGood(p)) {
      c.state = RTU_BAD_CRC;
    } else if (p.buf[0] != c.id || (p.buf[1] & 0x7F) != c.fc) {
      c.state = RTU_BAD_REPLY;                 // an answer to something else
    } else if (p.buf[1] & 0x80) {
      c.exception = p.buf[2];
      c.state = RTU_EXCEPTION;
    } else {
      c.replyLen = p.len - 3;
      c.state = RTU_OK;
    }
    p.len = 0;
  } else if (c.id == 0 && c.tookMs >= 50) {
    c.replyLen = 0;                            // broadcast: no one answers
    c.state = RTU_OK;
  } else if (c.tookMs >= c.timeoutMs) {
    p.len = 0;
    c.state = RTU_TIMEOUT;
  }
  return c.state;
}

inline void rtuPrintResult(const RtuClient &c) {
  switch (c.state) {
    case RTU_OK:        Serial.print(F("OK"));        break;
    case RTU_TIMEOUT:   Serial.print(F("TIMEOUT"));   break;
    case RTU_BAD_CRC:   Serial.print(F("BAD CRC"));   break;
    case RTU_BAD_REPLY: Serial.print(F("BAD REPLY")); break;
    case RTU_EXCEPTION: mbPrintException(c.exception); break;
    default:            Serial.print(F("BUSY"));
  }
}

#endif
