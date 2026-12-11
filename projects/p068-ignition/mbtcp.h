// mbtcp.h - Modbus TCP: the same PDU as RTU, in a different envelope.
// No address byte and no CRC. Seven bytes go in front instead:
//   0-1 transaction number   the client picks it, the server echoes it
//   2-3 protocol             always 0
//   4-5 length               bytes that follow: unit + PDU
//   6   unit                 which device behind a gateway
// Explained in Projects 64 to 66. Include after modbus.h and net.h.
#ifndef MBTCP_H
#define MBTCP_H

const uint16_t MB_TCP_PORT = 502;
const uint8_t  MBAP        = 7;

// ------------------------------------------------------------- server
// One client at a time, which is what a small device can afford.
struct TcpSession {
  NetClient sock;
  uint8_t   buf[MBAP + 253];
  uint16_t  len;
  uint32_t  lastMs;          // last byte from the client
  uint16_t  requests, drops;
};

// Call every scan. True when buf holds one whole request: the PDU is
// at buf + MBAP and is tcpPduLen() long. Answer with tcpReply().
inline bool tcpRequestReady(NetServer &server, TcpSession &s) {
  if (!s.sock || !s.sock.connected()) {
    s.sock = server.available();               // a waiting client, if any
    s.len  = 0;
    if (!s.sock) return false;
    s.lastMs = millis();
  }
  while (s.sock.available() && s.len < sizeof(s.buf)) {
    s.buf[s.len++] = s.sock.read();
    s.lastMs = millis();
  }
  if (millis() - s.lastMs > 60000UL) {         // silent for a minute
    s.sock.stop();
    s.drops++;
    return false;
  }
  if (s.len < MBAP) return false;
  uint16_t follow = be16(s.buf + 4);
  if (be16(s.buf + 2) != 0 || follow < 2 || follow > 254) {
    s.sock.stop();                             // not Modbus: no way to
    s.drops++;                                 // find the next frame
    return false;
  }
  return s.len >= 6 + follow;
}

inline uint16_t tcpPduLen(const TcpSession &s) {
  return be16(s.buf + 4) - 1;
}

// Sends the reply PDU of n bytes that is now at buf + MBAP. The
// transaction number and the unit are still in place from the request.
inline void tcpReply(TcpSession &s, uint16_t n) {
  uint16_t used = 6 + be16(s.buf + 4);         // length of the request
  uint16_t rest = s.len - used;                // a second request behind it
  uint8_t  keep[12];
  if (rest > sizeof(keep)) rest = 0;           // more than one more: drop
  memcpy(keep, s.buf + used, rest);
  put16(s.buf + 4, n + 1);
  s.sock.write(s.buf, MBAP + n);
  memcpy(s.buf, keep, rest);
  s.len = rest;
  s.requests++;
}

// ------------------------------------------------------------- client
enum TcpResult : uint8_t {
  TCP_IDLE, TCP_WAIT, TCP_OK, TCP_TIMEOUT, TCP_NO_CONNECTION, TCP_BAD_REPLY, TCP_EXCEPTION
};

struct TcpClient {
  NetClient sock;
  IPAddress ip;
  uint16_t  timeoutMs;
  TcpResult state;
  uint16_t  transaction;
  uint8_t   fc, exception;
  uint8_t   buf[MBAP + 253];
  uint16_t  len, replyLen;
  uint32_t  sentMs, tookMs;
  uint16_t  connects;
  uint8_t  *reply() { return buf + MBAP; }
};

// Starts one transaction. Opens the connection if it is not open.
// Opening can take seconds when the server is not there: that is the
// one place this client waits.
inline void tcpRequest(TcpClient &c, uint8_t unit, const uint8_t *pdu, uint16_t n) {
  if (!c.sock.connected()) {
    c.sock.stop();
    if (!c.sock.connect(c.ip, MB_TCP_PORT)) {
      c.state = TCP_NO_CONNECTION;
      return;
    }
    c.connects++;
  }
  while (c.sock.available()) c.sock.read();    // nothing stale
  c.transaction++;
  put16(c.buf, c.transaction);
  put16(c.buf + 2, 0);
  put16(c.buf + 4, n + 1);
  c.buf[6] = unit;
  memcpy(c.buf + MBAP, pdu, n);
  c.sock.write(c.buf, MBAP + n);
  c.fc     = pdu[0];
  c.len    = 0;
  c.sentMs = millis();
  c.state  = TCP_WAIT;
}

inline TcpResult tcpClientPoll(TcpClient &c) {
  if (c.state != TCP_WAIT) return c.state;
  c.tookMs = millis() - c.sentMs;
  while (c.sock.available() && c.len < sizeof(c.buf)) c.buf[c.len++] = c.sock.read();
  if (c.len >= MBAP && c.len >= 6 + be16(c.buf + 4)) {
    if (be16(c.buf) != c.transaction || (c.buf[MBAP] & 0x7F) != c.fc) {
      c.state = TCP_BAD_REPLY;
      c.sock.stop();                           // start clean next time
    } else if (c.buf[MBAP] & 0x80) {
      c.exception = c.buf[MBAP + 1];
      c.state = TCP_EXCEPTION;
    } else {
      c.replyLen = be16(c.buf + 4) - 1;
      c.state = TCP_OK;
    }
  } else if (c.tookMs >= c.timeoutMs) {
    c.state = TCP_TIMEOUT;
    c.sock.stop();                             // a late reply must not be
  }                                            // taken for the next one
  return c.state;
}

inline void tcpPrintResult(const TcpClient &c) {
  switch (c.state) {
    case TCP_OK:            Serial.print(F("OK"));            break;
    case TCP_TIMEOUT:       Serial.print(F("TIMEOUT"));       break;
    case TCP_NO_CONNECTION: Serial.print(F("NO CONNECTION")); break;
    case TCP_BAD_REPLY:     Serial.print(F("BAD REPLY"));     break;
    case TCP_EXCEPTION:     mbPrintException(c.exception);    break;
    default:                Serial.print(F("BUSY"));
  }
}

#endif
