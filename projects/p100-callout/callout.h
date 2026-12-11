// callout.h - deciding that an alarm needs a person, and saying so
// until a person answers.
// 101 Arduino SCADA Projects, Project 100. Include after site.h and
// mqtt.h.
//
// GW-1 does not telephone anybody. It publishes one retained message,
// the callout, which says either CALL or IDLE. A program on a PC, the
// dialer (tools/callout.py), reads it and works down a list of
// people. A person answers by sending their name to the ack topic.
// Each side watches the other: GW-1 raises an alarm of its own when
// the dialer's heartbeat stops, and the dialer calls out when GW-1
// goes offline.
//
//   pecanflat/GW1/callout   retained   CALL <n> P<p> <tag> <text>; <k> unacknowledged
//                                      IDLE <n> <how it ended>
//   pecanflat/GW1/ack       a name: acknowledges every alarm
//   pecanflat/DIALER/beat   anything, every 10 s, from the dialer
#ifndef CALLOUT_H
#define CALLOUT_H

#ifndef CALL_PRIORITY
#define CALL_PRIORITY 2                // this priority and more urgent
#endif
#ifndef CALL_DELAY_S
#define CALL_DELAY_S 60                // unacknowledged this long: call
#endif
#ifndef CALL_REPEAT_S
#define CALL_REPEAT_S 30               // say it again this often
#endif
#ifndef DIALER_WATCH_S
#define DIALER_WATCH_S 35              // the dialer is missed after this
#endif

bool     calling = false;
uint16_t callSeq = 0;
uint32_t callSaidMs = 0, dialerMs = 0;
bool     dialerSeen = false;
char     ackBy[16] = "";
int8_t   callFor = -1;                 // the alarm being called about

// The most urgent alarm that has waited long enough, or -1. The
// alarm about the dialer itself is left out: nobody can be called
// through a dialer that is not there. It shows on the screens.
inline int8_t calloutWorst(uint8_t &waiting) {
  int8_t worst = -1;
  uint32_t nowS = millis() / 1000;
  waiting = 0;
  for (uint8_t k = 0; k < ALARM_N; k++) {
    const SiteAlarm &a = alarm[k];
    if (k == A_DIALER || a.priority > CALL_PRIORITY) continue;
    // Present and not yet seen. One that has already gone stays on
    // the list for the morning, and wakes nobody.
    if (a.state != AL_UNACK) continue;
    waiting++;
    if (nowS - a.sinceS < CALL_DELAY_S) continue;
    if (worst < 0 || a.priority < alarm[worst].priority) worst = k;
  }
  return worst;
}

inline void calloutSay(Mqtt &m, uint8_t waiting) {
  char text[96];
  if (calling) {
    const SiteAlarm &a = alarm[callFor];
    snprintf(text, sizeof(text), "CALL %u P%u %s %s; %u unacknowledged",
             callSeq, a.priority, a.tag, a.text, waiting);
  } else if (ackBy[0]) {
    snprintf(text, sizeof(text), "IDLE %u acknowledged by %s", callSeq, ackBy);
  } else if (callSeq) {
    snprintf(text, sizeof(text), "IDLE %u cleared before it was answered", callSeq);
  } else {
    snprintf(text, sizeof(text), "IDLE 0");
  }
  mqttPublish(m, "pecanflat/GW1/callout", text, 1, true);
  callSaidMs = millis();
  Serial.print(F("callout: "));
  Serial.println(text);
}

// Call from a 1000 ms task.
inline void calloutStep(Mqtt &m) {
  uint8_t waiting;
  int8_t worst = calloutWorst(waiting);
  if (!calling && worst >= 0) {
    calling = true;
    callFor = worst;
    callSeq++;
    calloutCount++;
    ackBy[0] = '\0';
    calloutSay(m, waiting);
  } else if (calling && waiting == 0) {
    calling = false;                   // seen, or gone: nothing is waiting
    calloutSay(m, 0);
  } else if (calling && millis() - callSaidMs >= CALL_REPEAT_S * 1000UL) {
    if (worst >= 0) callFor = worst;
    calloutSay(m, waiting);
  }
  bool heard = dialerSeen && millis() - dialerMs < DIALER_WATCH_S * 1000UL;
  bool grace = millis() < DIALER_WATCH_S * 1000UL;       // just started
  alarmSet(A_DIALER, !heard && !grace);
  calloutState = alarm[A_DIALER].present ? 2 : calling ? 1 : 0;
}

// A message on one of the two topics this file listens to.
inline bool calloutMessage(char *topic, uint8_t *data, uint16_t len, bool retained) {
  if (strcmp(topic, "pecanflat/DIALER/beat") == 0) {
    dialerMs = millis();
    dialerSeen = true;
    return true;
  }
  if (strcmp(topic, "pecanflat/GW1/ack") != 0) return false;
  // A retained acknowledgment would acknowledge every future alarm
  // the moment GW-1 connected. It is refused.
  if (retained) { Serial.println(F("ack REFUSED: retained")); return true; }
  char who[16];
  uint8_t n = 0;
  for (uint16_t i = 0; i < len && n < sizeof(who) - 1; i++) {
    char c = (char)data[i];
    if (c > ' ' && c < 127) who[n++] = c;
  }
  who[n] = '\0';
  if (n == 0) { Serial.println(F("ack REFUSED: no name")); return true; }
  strcpy(ackBy, who);
  Serial.print(F("ACK BY "));
  Serial.println(who);
  if (!alarmAck(255)) Serial.println(F("nothing to acknowledge"));
  return true;
}

inline void calloutOnConnect(Mqtt &m) {
  mqttSubscribe(m, "pecanflat/GW1/ack", 1);
  mqttSubscribe(m, "pecanflat/DIALER/beat", 0);
  uint8_t waiting;
  calloutWorst(waiting);
  calloutSay(m, waiting);              // the state now, whatever it is
}

inline void calloutPrint() {
  Serial.print(F("callout "));       Serial.print(calling ? F("CALLING") : F("idle"));
  Serial.print(F("  number "));      Serial.print(callSeq);
  Serial.print(F("  dialer "));
  if (!dialerSeen) Serial.println(F("never heard"));
  else { Serial.print((millis() - dialerMs) / 1000); Serial.println(F(" s ago")); }
}

#endif
