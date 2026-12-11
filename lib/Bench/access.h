// access.h - who is at the panel, and what they may do.
// 101 Arduino SCADA Projects, Part IX. No hardware in this file.
//
// Three levels. Anyone may look. An OPERATOR may acknowledge alarms.
// A SUPERVISOR may also change setpoints. A level is reached with a
// PIN, lasts while the panel is in use, and ends by itself after
// ACCESS_IDLE_MS without a key. Three wrong PINs lock PIN entry for
// ACCESS_LOCK_MS.
//
// The PINs are in config.h. Be clear about what this is. A four
// digit PIN has ten thousand values, and anyone who can read the
// sketch can read the PINs. It keeps honest people from changing
// what they should not, and it puts a name on every change. The
// lockout and the journal do the real work.
#ifndef ACCESS_H
#define ACCESS_H

#ifndef ACCESS_IDLE_MS
#define ACCESS_IDLE_MS 120000
#endif
#ifndef ACCESS_LOCK_MS
#define ACCESS_LOCK_MS 60000
#endif

enum AccessLevel  : uint8_t { AL_VIEW, AL_OPERATOR, AL_SUPERVISOR };
enum AccessResult : uint8_t { AR_OK, AR_WRONG, AR_LOCKED_NOW, AR_LOCKED };
const char *const ACCESS_NAME[] = { "VIEW", "OPERATOR", "SUPERVISOR" };

struct Access {
  AccessLevel level;
  uint32_t    lastMs;        // the last key
  uint8_t     wrong;         // wrong PINs in a row
  bool        locked;
  uint32_t    lockMs;
  uint16_t    logins, refusals;
};
Access access = { AL_VIEW, 0, 0, false, 0, 0, 0 };

// Compares all of both, whatever is found, so that the time taken
// says nothing about how much of a guess was right.
inline bool pinMatches(const char *typed, const char *pin) {
  uint8_t diff = strlen(typed) ^ strlen(pin);
  for (uint8_t i = 0; pin[i]; i++) diff |= pin[i] ^ (i < strlen(typed) ? typed[i] : 0);
  return diff == 0;
}

inline uint32_t accessLockLeft() {
  if (!access.locked) return 0;
  uint32_t gone = millis() - access.lockMs;
  if (gone >= ACCESS_LOCK_MS) { access.locked = false; access.wrong = 0; return 0; }
  return (ACCESS_LOCK_MS - gone + 999) / 1000;
}

inline AccessResult accessTry(const char *typed) {
  if (accessLockLeft()) { access.refusals++; return AR_LOCKED; }
  bool op = pinMatches(typed, PIN_OPERATOR), sup = pinMatches(typed, PIN_SUPERVISOR);
  if (op || sup) {
    access.level  = sup ? AL_SUPERVISOR : AL_OPERATOR;
    access.wrong  = 0;
    access.lastMs = millis();
    access.logins++;
    return AR_OK;
  }
  access.refusals++;
  if (++access.wrong >= 3) {
    access.locked = true;
    access.lockMs = millis();
    return AR_LOCKED_NOW;
  }
  return AR_WRONG;
}

inline void accessKey()    { access.lastMs = millis(); }
inline void accessLogout() { access.level = AL_VIEW; }
inline bool accessMay(AccessLevel need) { return access.level >= need; }

// Call every scan. True, once, when the level has just timed out.
inline bool accessTick() {
  if (access.level == AL_VIEW || millis() - access.lastMs < ACCESS_IDLE_MS) return false;
  access.level = AL_VIEW;
  return true;
}

#endif
