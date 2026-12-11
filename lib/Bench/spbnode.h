// spbnode.h - GW-1 as a Sparkplug B edge node. It keeps the session
// state the specification asks for: a death certificate left with the
// broker, a birth certificate on every connection, a sequence number
// on every message, and data sent by exception.
// Explained in Projects 71 to 73. Include after mqtt.h, spb.h,
// clock.h, and edge.h.
//
// config.h sets:
//   SPB_GROUP, SPB_NODE   the group and edge node names
//   SPB_SEND_DATA  1      send DATA messages and obey commands (P72)
//   SPB_STORE      1      keep data while the broker is away    (P73)
#ifndef SPBNODE_H
#define SPBNODE_H

Mqtt mqtt;

uint8_t  spbSeq   = 0;       // 0 to 255, on every message but a death
uint8_t  spbBdSeq = 255;     // birth/death number: ties a death to its birth
uint8_t  spbDeath[48];       // the NDEATH payload, held by the broker
char     spbWillTopic[64], spbTopic[72];
uint8_t  spbOut[900];
bool     spbBorn[DEV_N] = { false, false };
bool     spbRebirth = false;
bool     spbHold = false;    // test aid: stay away from the broker
uint16_t spbBirths = 0, spbDataMsgs = 0, spbCommands = 0;

inline const char *spbTopicFor(const char *type, const char *device) {
  if (device) snprintf(spbTopic, sizeof(spbTopic), "spBv1.0/%s/%s/%s/%s", SPB_GROUP, type, SPB_NODE, device);
  else        snprintf(spbTopic, sizeof(spbTopic), "spBv1.0/%s/%s/%s", SPB_GROUP, type, SPB_NODE);
  return spbTopic;
}

inline uint8_t spbType(const Tag &t) {
  return t.kind == K_FLOAT ? SPB_FLOAT : t.kind == K_BOOL ? SPB_BOOLEAN : SPB_INT32;
}
inline uint16_t spbAlias(uint8_t tagIndex) { return 10 + tagIndex; }

inline bool spbPublish(const char *type, const char *device, PbBuf &b) {
  spbEnd(b, spbSeq++);                 // wraps from 255 to 0 by itself
  if (b.overflow) return false;
  return mqttPublish(mqtt, spbTopicFor(type, device), b.p, b.len, 0, false);
}

// ---------------------------------------------------------------- store
#if SPB_STORE
struct Stored { uint64_t ts; float value; uint8_t tagIndex; };
const uint16_t STORE_N = 240;
Stored   store[STORE_N];
uint16_t storeHead = 0, storeCount = 0;
uint32_t storeLost = 0, storeSent = 0;

inline void storePut(uint8_t tagIndex, double value, uint64_t ts) {
  if (storeCount == STORE_N) {         // full: the oldest record goes
    storeHead = (storeHead + 1) % STORE_N;
    storeCount--;
    storeLost++;
  }
  Stored &s = store[(storeHead + storeCount) % STORE_N];
  s.ts = ts;
  s.value = value;
  s.tagIndex = tagIndex;
  storeCount++;
}
#endif

// ----------------------------------------------------- birth and death
// Before every connection: a new bdSeq, and a death certificate that
// carries it. The broker keeps the certificate and publishes it only
// if this node disappears without saying goodbye.
void spbBeforeConnect() {
  spbBdSeq++;
  PbBuf b;
  spbBegin(b, spbDeath, sizeof(spbDeath), clockNow());
  SpbMetric m = { "bdSeq", 0, clockNow(), SPB_INT64, false, (double)spbBdSeq, nullptr };
  spbAdd(b, m);                        // a death has no seq
  snprintf(spbWillTopic, sizeof(spbWillTopic), "spBv1.0/%s/NDEATH/%s", SPB_GROUP, SPB_NODE);
  mqtt.willTopic  = spbWillTopic;
  mqtt.willData   = spbDeath;
  mqtt.willLen    = b.len;
  mqtt.willQos    = 1;
  mqtt.willRetain = false;
}

inline void spbNodeBirth() {
  uint64_t now = clockNow();
  PbBuf b;
  spbSeq = 0;                          // a birth is always seq 0
  spbBegin(b, spbOut, sizeof(spbOut), now);
  SpbMetric bd  = { "bdSeq", 0, now, SPB_INT64, false, (double)spbBdSeq, nullptr };
  SpbMetric rb  = { "Node Control/Rebirth", 0, now, SPB_BOOLEAN, false, 0, nullptr };
  SpbMetric fw  = { "Properties/Firmware", 0, now, SPB_STRING, false, 0, FW_NAME " " FW_VERSION };
  SpbMetric cs  = { "Properties/Clock", 0, now, SPB_STRING, false, 0, clockSource };
  spbAdd(b, bd);
  spbAdd(b, rb);
  spbAdd(b, fw);
  spbAdd(b, cs);
  spbPublish("NBIRTH", nullptr, b);
  spbBirths++;
}

// Every metric of the device, with its name, its alias, its type, and
// its present value. After this, data messages use the alias alone.
inline void spbDeviceBirth(uint8_t d) {
  uint64_t now = clockNow();
  PbBuf b;
  spbBegin(b, spbOut, sizeof(spbOut), now);
  for (uint8_t i = 0; i < TAG_N; i++) {
    if (tag[i].dev != d) continue;
    SpbMetric m = { tag[i].name, spbAlias(i), now, spbType(tag[i]), false, tag[i].value, nullptr };
    spbAdd(b, m);
    tagMark(tag[i]);
  }
  spbPublish("DBIRTH", dev[d].name, b);
  spbBorn[d] = true;
}

inline void spbDeviceDeath(uint8_t d) {
  PbBuf b;
  spbBegin(b, spbOut, sizeof(spbOut), clockNow());
  spbPublish("DDEATH", dev[d].name, b);
  spbBorn[d] = false;
}

void spbOnConnect() {
  char filter[72];
  snprintf(filter, sizeof(filter), "spBv1.0/%s/NCMD/%s/#", SPB_GROUP, SPB_NODE);
  mqttSubscribe(mqtt, filter, 1);
  snprintf(filter, sizeof(filter), "spBv1.0/%s/DCMD/%s/#", SPB_GROUP, SPB_NODE);
  mqttSubscribe(mqtt, filter, 1);
  spbNodeBirth();
  for (uint8_t d = 0; d < DEV_N; d++) {
    spbBorn[d] = false;
    if (!deviceStale(dev[d])) spbDeviceBirth(d);
  }
}

// ------------------------------------------------------------ commands
uint8_t spbCmdDevice = 0;
void spbEachCommand(const SpbValue &v) {
  spbCommands++;
  if (strcmp(v.name, "Node Control/Rebirth") == 0) {
    if (v.hasValue && v.number != 0) spbRebirth = true;
    return;
  }
  // A device command names a tag, or uses the alias from the birth.
  int8_t i = v.name[0] ? tagFind(v.name) : (int8_t)(v.alias - 10);
  bool ok = i >= 0 && i < TAG_N && tag[i].dev == spbCmdDevice && v.hasValue
            && edgeWrite(i, v.number);
  Serial.print(F("command "));
  Serial.print(i >= 0 && i < TAG_N ? tag[i].name : "?");
  Serial.print(' ');
  Serial.print(v.number, 2);
  Serial.println(ok ? F(" sent to the station") : F(" REFUSED here"));
}

void spbOnMessage(char *topic, uint8_t *data, uint16_t len, bool retained) {
  if (retained) return;                // a command is never a stored message
  // spBv1.0/<group>/<type>/<node>[/<device>]
  char *type = strchr(topic + 9, '/');
  if (!type) return;
  type++;
  char *device = strchr(type, '/');
  device = device ? strchr(device + 1, '/') : nullptr;
  bool node = strncmp(type, "NCMD/", 5) == 0;
  bool devc = strncmp(type, "DCMD/", 5) == 0 && device;
  if (!node && !devc) return;
  spbCmdDevice = 255;
  if (devc) {
    for (uint8_t d = 0; d < DEV_N; d++) if (strcmp(device + 1, dev[d].name) == 0) spbCmdDevice = d;
    if (spbCmdDevice == 255 || !SPB_SEND_DATA) return;
  }
  if (!spbParse(data, len, spbEachCommand)) Serial.println(F("command: bad payload"));
}

// ---------------------------------------------------------------- data
// Called after each poll pass.
inline void spbAfterPass() {
  uint64_t now = clockNow();
  bool up = mqtt.state == MQ_UP;
  if (up && spbRebirth) {              // the host asked to be told again
    spbRebirth = false;
    spbNodeBirth();
    for (uint8_t d = 0; d < DEV_N; d++) if (!deviceStale(dev[d])) spbDeviceBirth(d);
    return;
  }
  for (uint8_t d = 0; d < DEV_N; d++) {
    bool stale = deviceStale(dev[d]);
    if (up && stale && spbBorn[d])  { spbDeviceDeath(d); continue; }   // lost
    if (up && !stale && !spbBorn[d]) { spbDeviceBirth(d); continue; }  // found
    if (stale || !SPB_SEND_DATA) continue;
    PbBuf b;
    uint8_t count = 0;
    if (up) spbBegin(b, spbOut, sizeof(spbOut), now);
    for (uint8_t i = 0; i < TAG_N; i++) {
      if (tag[i].dev != d || !tagChanged(tag[i])) continue;
      if (up) {
        SpbMetric m = { nullptr, spbAlias(i), now, spbType(tag[i]), false, tag[i].value, nullptr };
        spbAdd(b, m);
        count++;
      }
#if SPB_STORE
      else storePut(i, tag[i].value, now);
#endif
      tagMark(tag[i]);
    }
    if (count && spbPublish("DDATA", dev[d].name, b)) spbDataMsgs++;
  }
}

#if SPB_STORE
// Call every scan. After the births, what was kept is sent, oldest
// first, a few metrics at a time, marked as history so that the host
// files it under the time it happened and not the time it arrived.
uint32_t storeFlushMs = 0;
inline void storeFlush() {
  if (mqtt.state != MQ_UP || storeCount == 0 || millis() - storeFlushMs < 100) return;
  storeFlushMs = millis();
  uint8_t d = tag[store[storeHead].tagIndex].dev;
  if (!spbBorn[d]) return;             // births first
  PbBuf b;
  spbBegin(b, spbOut, sizeof(spbOut), clockNow());
  uint8_t n = 0;
  while (storeCount && n < 10 && tag[store[storeHead].tagIndex].dev == d) {
    Stored &s = store[storeHead];
    SpbMetric m = { nullptr, spbAlias(s.tagIndex), s.ts, spbType(tag[s.tagIndex]), true, s.value, nullptr };
    spbAdd(b, m);
    storeHead = (storeHead + 1) % STORE_N;
    storeCount--;
    n++;
  }
  if (spbPublish("DDATA", dev[d].name, b)) storeSent += n;
}
#endif

inline void spbNodeBegin() {
  mqtt.host          = MQTT_HOST;
  mqtt.port          = 1883;
  mqtt.clientId      = SPB_GROUP "-" SPB_NODE;
  mqtt.keepAlive     = 30;
  mqtt.beforeConnect = spbBeforeConnect;
  mqtt.onConnect     = spbOnConnect;
  mqtt.onMessage     = spbOnMessage;
}

// Call every scan.
inline void spbLoop() {
  if (!spbHold)                  mqttLoop(mqtt);
  else if (mqtt.state != MQ_DOWN) mqDrop(mqtt);    // walk away, no goodbye
  if (edgeFresh) {
    edgeFresh = false;
    spbAfterPass();
  }
#if SPB_STORE
  storeFlush();
#endif
}

inline void spbPrint() {
  mqttPrint(mqtt);
  Serial.print(F("bdSeq "));       Serial.print(spbBdSeq);
  Serial.print(F("  seq "));       Serial.print(spbSeq);
  Serial.print(F("  births "));    Serial.print(spbBirths);
  Serial.print(F("  data "));      Serial.print(spbDataMsgs);
  Serial.print(F("  commands "));  Serial.println(spbCommands);
#if SPB_STORE
  Serial.print(F("stored "));      Serial.print(storeCount);
  Serial.print(F("  forwarded ")); Serial.print(storeSent);
  Serial.print(F("  lost "));      Serial.println(storeLost);
#endif
}

#endif
