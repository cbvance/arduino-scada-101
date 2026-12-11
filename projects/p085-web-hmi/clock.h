// clock.h - the time of day, in milliseconds since 1970 UTC, kept from
// millis() between corrections, and corrected from an NTP server.
// Explained in Project 74. Include after net.h.
// config.h may set NTP_SERVER (a name or an address) and NTP_EVERY_S.
#ifndef CLOCK_H
#define CLOCK_H

#if defined(NET_ETHERNET)
  #include <EthernetUdp.h>
  typedef EthernetUDP NetUdp;
#else
  #include <WiFiUdp.h>
  typedef WiFiUDP NetUdp;
#endif
#ifndef NTP_SERVER
#define NTP_SERVER "pool.ntp.org"
#endif
#ifndef NTP_EVERY_S
#define NTP_EVERY_S 3600
#endif

// ------------------------------------------------------------ the clock
uint64_t clockBaseMs  = 0;       // epoch ms at the moment millis() was 0
uint32_t clockLastMs  = 0;
uint32_t clockWraps   = 0;       // millis() rolls over every 49.7 days
bool     clockValid   = false;   // false: counting from power-up
const char *clockSource = "none";

inline uint64_t clockUptimeMs() {
  uint32_t now = millis();
  if (now < clockLastMs) clockWraps++;
  clockLastMs = now;
  return ((uint64_t)clockWraps << 32) | now;
}
inline uint64_t clockNow() {     // milliseconds since 1970-01-01 UTC
  return clockBaseMs + clockUptimeMs();
}
// Returns the correction made, in ms (new minus old).
inline int32_t clockSet(uint64_t epochMs, const char *source) {
  uint64_t old = clockNow();
  clockBaseMs  = epochMs - clockUptimeMs();
  int64_t step = (int64_t)(epochMs - old);
  bool first   = !clockValid;
  clockValid   = true;
  clockSource  = source;
  if (first || step > 2000000000LL || step < -2000000000LL) return 0;
  return (int32_t)step;
}

// ------------------------------------------------- calendar arithmetic
struct DateTime { uint16_t year; uint8_t month, day, hour, minute, second; };

// Days since 1970-01-01 for a civil date, and back. Valid from 1970.
inline uint32_t daysFromCivil(uint16_t y, uint8_t m, uint8_t d) {
  y -= m <= 2;
  uint32_t era = y / 400;
  uint32_t yoe = y - era * 400;
  uint32_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  uint32_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097UL + doe - 719468UL;
}
inline DateTime toDateTime(uint32_t epochS) {
  DateTime t;
  uint32_t z   = epochS / 86400UL + 719468UL;
  uint32_t rem = epochS % 86400UL;
  uint32_t era = z / 146097UL;
  uint32_t doe = z - era * 146097UL;
  uint32_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  uint32_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  uint32_t mp  = (5 * doy + 2) / 153;
  t.day    = doy - (153 * mp + 2) / 5 + 1;
  t.month  = mp < 10 ? mp + 3 : mp - 9;
  t.year   = yoe + era * 400 + (t.month <= 2);
  t.hour   = rem / 3600;
  t.minute = rem % 3600 / 60;
  t.second = rem % 60;
  return t;
}
inline uint32_t toEpoch(const DateTime &t) {
  return daysFromCivil(t.year, t.month, t.day) * 86400UL
         + t.hour * 3600UL + t.minute * 60UL + t.second;
}

// ISO 8601, UTC: 2026-12-10T22:15:07Z. buf needs 21 bytes.
inline void clockFormat(uint64_t epochMs, char *buf) {
  DateTime t = toDateTime((uint32_t)(epochMs / 1000));
  snprintf(buf, 21, "%04u-%02u-%02uT%02u:%02u:%02uZ",
           t.year, t.month, t.day, t.hour, t.minute, t.second);
}
inline void clockPrint() {
  char buf[21];
  clockFormat(clockNow(), buf);
  Serial.print(buf);
  Serial.print(F("  source "));
  Serial.print(clockSource);
  if (!clockValid) Serial.print(F("  NOT SET: counting from power-up"));
  Serial.println();
}

// ------------------------------------------------------------------ NTP
// One 48-byte question, one 48-byte answer, over UDP port 123.
NetUdp   ntpUdp;
bool     ntpWaiting = false, ntpEver = false;
uint32_t ntpSentMs = 0, ntpLastOkMs = 0, ntpLastTryMs = 0;
int32_t  ntpLastStepMs = 0;      // the last correction
uint16_t ntpGood = 0, ntpBad = 0;
void   (*ntpOnSync)() = nullptr;

inline void ntpBegin() {
  ntpUdp.begin(2390);            // any local port
}

inline void ntpAsk() {
  uint8_t q[48];
  memset(q, 0, sizeof(q));
  q[0] = 0x1B;                   // no leap warning, version 3, client
  while (ntpUdp.parsePacket() > 0) { }       // drop any old answer
  ntpUdp.beginPacket(NTP_SERVER, 123);
  ntpUdp.write(q, sizeof(q));
  ntpUdp.endPacket();
  ntpSentMs    = millis();
  ntpLastTryMs = ntpSentMs;
  ntpWaiting   = true;
}

// Call every scan. Asks at start, then every NTP_EVERY_S, and every
// 15 s while it has never had an answer.
inline void ntpLoop() {
  uint32_t now = millis();
  if (ntpWaiting) {
    if (ntpUdp.parsePacket() >= 48) {
      uint8_t a[48];
      ntpUdp.read(a, 48);
      uint32_t trip = now - ntpSentMs;
      uint32_t secs = ((uint32_t)a[40] << 24) | ((uint32_t)a[41] << 16)
                      | ((uint32_t)a[42] << 8) | a[43];
      uint32_t frac = ((uint32_t)a[44] << 8) | a[45];          // top 16 bits
      bool ok = (a[0] & 0x07) == 4            // mode 4: a server answering
                && a[1] >= 1 && a[1] <= 15    // stratum: it has the time
                && secs > 3913056000UL;       // later than 2024
      ntpWaiting = false;
      if (ok) {
        // NTP counts from 1900. Unix time counts from 1970.
        uint64_t ms = (uint64_t)(secs - 2208988800UL) * 1000
                      + (frac * 1000UL >> 16) + trip / 2;
        ntpLastStepMs = clockSet(ms, "NTP");
        ntpLastOkMs   = now;
        ntpEver       = true;
        ntpGood++;
        if (ntpOnSync) ntpOnSync();
      } else {
        ntpBad++;
      }
    } else if (now - ntpSentMs > 2000) {
      ntpWaiting = false;                    // no answer
      ntpBad++;
    }
    return;
  }
  uint32_t every = ntpEver ? (uint32_t)NTP_EVERY_S * 1000UL : 15000UL;
  if (netUp() && (ntpLastTryMs == 0 || now - ntpLastTryMs >= every)) ntpAsk();
}

inline void ntpPrint() {
  Serial.print(F("NTP good "));       Serial.print(ntpGood);
  Serial.print(F("  bad "));          Serial.print(ntpBad);
  Serial.print(F("  last step ms ")); Serial.print(ntpLastStepMs);
  if (ntpEver) {
    Serial.print(F("  age s "));
    Serial.print((millis() - ntpLastOkMs) / 1000);
  }
  Serial.println();
}

#endif
