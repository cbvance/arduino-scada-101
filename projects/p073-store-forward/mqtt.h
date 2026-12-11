// mqtt.h - an MQTT 3.1.1 client, written out so that every packet can
// be explained. 101 Arduino SCADA Projects, Part VII. No library.
// It connects (with a will), publishes at QoS 0 or 1, subscribes,
// receives, answers with PUBACK, and keeps the connection alive.
// It does not resend an unacknowledged QoS 1 publish: Project 73
// deals with lost data in a better way.
// Explained in Projects 69 and 70. Include after net.h.
#ifndef MQTT_H
#define MQTT_H

#ifndef MQTT_TX_MAX
#define MQTT_TX_MAX 1024
#endif
#ifndef MQTT_RX_MAX
#define MQTT_RX_MAX 512
#endif

// The socket. Project 95 defines MQTT_SOCKET as WiFiSSLClient before
// including this file, and the same client then runs inside TLS.
#ifndef MQTT_SOCKET
#define MQTT_SOCKET NetClient
#endif

enum MqttState : uint8_t { MQ_DOWN, MQ_WAIT_CONNACK, MQ_UP };

struct Mqtt {
  const char *host;          // the broker
  uint16_t    port;          // 1883 without TLS
  const char *clientId;      // unique on the broker
  uint16_t    keepAlive;     // seconds
  // The will: what the broker publishes if this client vanishes.
  const char    *willTopic;
  const uint8_t *willData;
  uint16_t       willLen;
  uint8_t        willQos;
  bool           willRetain;
  // A name and password for the broker. Leave null for none. Without
  // TLS they cross the network in plain text (Project 95).
  const char *username;
  const char *password;
  // Hooks. Any may be left null.
  void (*beforeConnect)();   // last chance to change the will
  void (*onConnect)();       // subscribe and announce here
  void (*onMessage)(char *topic, uint8_t *data, uint16_t len, bool retained);

  MQTT_SOCKET sock;
  MqttState state;
  uint32_t  lastTry, lastTx, lastRx;
  uint16_t  packetId;
  uint8_t   tx[MQTT_TX_MAX];
  uint8_t   rx[MQTT_RX_MAX];
  uint16_t  rxLen;
  uint16_t  connects, drops, sent, received, acks;
  uint8_t   refused;         // CONNACK return code, if not 0
  bool      tried;
};

// ------------------------------------------------------------ building
inline uint16_t mqPutStr(uint8_t *p, const char *s) {
  uint16_t n = strlen(s);
  p[0] = n >> 8;
  p[1] = n & 0xFF;
  memcpy(p + 2, s, n);
  return n + 2;
}

// Writes the fixed header in front of a body that is already at
// tx + 5, and sends it. The length is 1 to 4 bytes, 7 bits each.
inline bool mqSend(Mqtt &m, uint8_t type, uint16_t bodyLen) {
  uint8_t head[5];
  uint8_t n = 0;
  uint16_t left = bodyLen;
  head[n++] = type;
  do {
    uint8_t b = left & 0x7F;
    left >>= 7;
    head[n++] = left ? (b | 0x80) : b;
  } while (left);
  uint8_t *start = m.tx + 5 - n;
  memcpy(start, head, n);
  uint16_t total = n + bodyLen;
  bool ok = m.sock.write(start, total) == total;
  m.lastTx = millis();
  return ok;
}

inline void mqDrop(Mqtt &m) {
  m.sock.stop();
  if (m.state != MQ_DOWN) m.drops++;
  m.state = MQ_DOWN;
  m.rxLen = 0;
}

// ---------------------------------------------------------- publishing
// False if the client is not connected or the message does not fit.
inline bool mqttPublish(Mqtt &m, const char *topic, const uint8_t *data,
                        uint16_t len, uint8_t qos = 0, bool retain = false) {
  if (m.state != MQ_UP) return false;
  uint16_t need = 2 + strlen(topic) + (qos ? 2 : 0) + len;
  if (need > MQTT_TX_MAX - 5) return false;
  uint8_t *p = m.tx + 5;
  uint16_t n = mqPutStr(p, topic);
  if (qos) {
    if (++m.packetId == 0) m.packetId = 1;
    p[n++] = m.packetId >> 8;
    p[n++] = m.packetId & 0xFF;
  }
  memcpy(p + n, data, len);
  m.sent++;
  return mqSend(m, 0x30 | (qos << 1) | (retain ? 1 : 0), n + len);
}

inline bool mqttPublish(Mqtt &m, const char *topic, const char *text,
                        uint8_t qos = 0, bool retain = false) {
  return mqttPublish(m, topic, (const uint8_t *)text, strlen(text), qos, retain);
}

inline bool mqttSubscribe(Mqtt &m, const char *filter, uint8_t qos) {
  if (m.state != MQ_UP) return false;
  uint8_t *p = m.tx + 5;
  if (++m.packetId == 0) m.packetId = 1;
  p[0] = m.packetId >> 8;
  p[1] = m.packetId & 0xFF;
  uint16_t n = 2 + mqPutStr(p + 2, filter);
  p[n++] = qos;
  return mqSend(m, 0x82, n);
}

// ---------------------------------------------------------- connecting
inline void mqConnect(Mqtt &m) {
  m.lastTry = millis();
  m.tried   = true;
  if (m.beforeConnect) m.beforeConnect();
  m.sock.stop();
  if (!m.sock.connect(m.host, m.port)) return;     // can take seconds
  uint8_t *p = m.tx + 5;
  uint16_t n = mqPutStr(p, "MQTT");                // protocol name
  p[n++] = 4;                                      // level 4 = 3.1.1
  uint8_t flags = 0x02;                            // clean session
  if (m.willTopic) flags |= 0x04 | (m.willQos << 3) | (m.willRetain ? 0x20 : 0);
  if (m.username)  flags |= 0x80;
  if (m.username && m.password) flags |= 0x40;
  p[n++] = flags;
  p[n++] = m.keepAlive >> 8;
  p[n++] = m.keepAlive & 0xFF;
  n += mqPutStr(p + n, m.clientId);
  if (m.willTopic) {
    n += mqPutStr(p + n, m.willTopic);
    p[n++] = m.willLen >> 8;
    p[n++] = m.willLen & 0xFF;
    memcpy(p + n, m.willData, m.willLen);
    n += m.willLen;
  }
  if (m.username) n += mqPutStr(p + n, m.username);
  if (m.username && m.password) n += mqPutStr(p + n, m.password);
  mqSend(m, 0x10, n);
  m.state  = MQ_WAIT_CONNACK;
  m.lastRx = millis();
  m.rxLen  = 0;
}

// ----------------------------------------------------------- receiving
// One whole packet is in rx: type, length bytes, then body.
inline void mqHandle(Mqtt &m, uint8_t type, uint8_t *body, uint16_t len) {
  switch (type & 0xF0) {
    case 0x20:                                     // CONNACK
      if (len == 2 && body[1] == 0) {
        m.state = MQ_UP;
        m.connects++;
        m.refused = 0;
        if (m.onConnect) m.onConnect();
      } else {
        m.refused = len == 2 ? body[1] : 255;
        mqDrop(m);
      }
      break;
    case 0x30: {                                   // PUBLISH, to us
      uint8_t  qos = (type >> 1) & 3;
      uint16_t tl  = ((uint16_t)body[0] << 8) | body[1];
      if (tl + 2 + (qos ? 2 : 0) > len) break;     // malformed
      uint8_t *payload = body + 2 + tl;
      uint16_t id = 0;
      if (qos) {
        id = ((uint16_t)payload[0] << 8) | payload[1];
        payload += 2;
      }
      uint16_t plen = len - (payload - body);
      // Make the topic a C string: move it down over its length bytes.
      memmove(body, body + 2, tl);
      body[tl] = '\0';
      m.received++;
      if (qos == 1) {                              // acknowledge first
        uint8_t *p = m.tx + 5;
        p[0] = id >> 8;
        p[1] = id & 0xFF;
        mqSend(m, 0x40, 2);
      }
      if (m.onMessage) m.onMessage((char *)body, payload, plen, type & 1);
      break;
    }
    case 0x40: m.acks++; break;                    // PUBACK
    default: break;                                // SUBACK, PINGRESP
  }
}

// Call every scan.
inline void mqttLoop(Mqtt &m) {
  uint32_t now = millis();
  if (m.state == MQ_DOWN) {
    if (!m.tried || now - m.lastTry >= 5000) {      // try, then every 5 s
      if (netUp()) mqConnect(m);
      else         m.lastTry = now;
    }
    return;
  }
  if (!m.sock.connected()) { mqDrop(m); return; }
  while (m.sock.available() && m.rxLen < MQTT_RX_MAX) {
    m.rx[m.rxLen++] = m.sock.read();
    m.lastRx = now;
    // Is there a whole packet yet?
    if (m.rxLen < 2) continue;
    uint32_t len = 0;
    uint8_t  i = 1, shift = 0;
    bool     headDone = false;
    while (i < m.rxLen && i <= 4) {
      len |= (uint32_t)(m.rx[i] & 0x7F) << shift;
      shift += 7;
      if (!(m.rx[i++] & 0x80)) { headDone = true; break; }
    }
    if (!headDone) continue;
    if (len + i > MQTT_RX_MAX) { mqDrop(m); return; }   // too big for us
    if (m.rxLen < len + i) continue;
    m.rxLen = 0;
    mqHandle(m, m.rx[0], m.rx + i, len);
    if (m.state == MQ_DOWN) return;
  }
  uint32_t ka = (uint32_t)m.keepAlive * 1000;
  if (m.state == MQ_WAIT_CONNACK && now - m.lastRx > 5000) { mqDrop(m); return; }
  if (now - m.lastRx > ka + ka / 2) { mqDrop(m); return; }  // broker silent
  if (m.state == MQ_UP && now - m.lastTx > ka / 2) mqSend(m, 0xC0, 0);  // PINGREQ
}

inline void mqttPrint(const Mqtt &m) {
  Serial.print(F("broker "));
  Serial.print(m.state == MQ_UP ? F("UP") : F("DOWN"));
  Serial.print(F("  connects "));  Serial.print(m.connects);
  Serial.print(F("  drops "));     Serial.print(m.drops);
  Serial.print(F("  sent "));      Serial.print(m.sent);
  Serial.print(F("  received "));  Serial.println(m.received);
}

#endif
