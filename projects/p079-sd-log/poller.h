// poller.h - a Modbus RTU client that works through a list of
// requests, over and over, and keeps score for each device.
// Explained in Project 59 (the list) and Project 67 (what it does
// when a device stops answering). Include after mbrtu.h.
#ifndef POLLER_H
#define POLLER_H

const uint8_t  FAIL_LIMIT = 3;         // failures in a row before FAILED
const uint32_t RETRY_MS   = 5000;      // how often a failed device is tried

struct Device {
  uint8_t     id;
  const char *name;
  uint8_t     fails;         // failures in a row
  bool        failed;
  uint32_t    retryMs;       // when a failed device was last tried
  uint32_t    lastOkMs;
  uint32_t    ok, errors;
};

// One line of the list. A read (function 1 to 4) fills data. A write
// (function 16) sends data. Bits are read one per element of data.
struct PollItem {
  uint8_t   dev;             // index into the device table
  uint8_t   fc;
  uint16_t  addr;
  uint8_t   qty;
  uint16_t *data;
  bool      enabled;
};

struct Poller {
  RtuClient *client;
  Device    *dev;
  PollItem  *item;
  uint8_t    itemN;
  uint16_t   periodMs;       // one pass through the list starts this often
  uint16_t   gapMs;          // quiet time between transactions
  void     (*onPass)();      // called at the end of each pass
  uint8_t    at;
  bool       busy;
  uint32_t   idleMs, passMs;
  uint16_t   passTook;       // how long the last pass took
};

inline bool deviceStale(const Device &d) {
  return d.failed || d.ok == 0;
}

inline void pollerFinish(Poller &p, RtuResult r) {
  RtuClient &c = *p.client;
  PollItem  &it = p.item[p.at];
  Device    &d  = p.dev[it.dev];
  if (r == RTU_OK) {
    if (it.fc == FC_READ_HOLDING || it.fc == FC_READ_INPUT) {
      for (uint8_t i = 0; i < it.qty; i++) it.data[i] = be16(c.reply() + 2 + 2 * i);
    } else if (it.fc == FC_READ_COILS || it.fc == FC_READ_DISCRETE) {
      for (uint8_t i = 0; i < it.qty; i++) {
        it.data[i] = (c.reply()[2 + i / 8] >> (i % 8)) & 1;
      }
    }
  }
  // An exception is still an answer: the device is there.
  if (r == RTU_OK || r == RTU_EXCEPTION) {
    if (d.failed) {
      Serial.print(d.name);
      Serial.println(F(" BACK"));
    }
    d.fails    = 0;
    d.failed   = false;
    d.lastOkMs = millis();
    if (r == RTU_OK) d.ok++;
    else             d.errors++;
  } else {
    d.errors++;
    d.retryMs = millis();
    if (d.fails < 255) d.fails++;
    if (d.fails >= FAIL_LIMIT && !d.failed) {
      d.failed = true;
      Serial.print(d.name);
      Serial.print(F(" FAILED: "));
      rtuPrintResult(c);
      Serial.println();
    }
  }
}

inline void pollerNext(Poller &p) {
  if (++p.at >= p.itemN) {
    p.at = 0;
    p.passTook = millis() - p.passMs;
    if (p.onPass) p.onPass();
  }
}

// Call every scan. Never waits. True while a transaction is under way.
inline bool pollerStep(Poller &p) {
  RtuClient &c = *p.client;
  if (p.busy) {
    RtuResult r = rtuClientPoll(c);
    if (r == RTU_WAIT) return true;
    pollerFinish(p, r);
    p.busy   = false;
    p.idleMs = millis();
    pollerNext(p);
    return false;
  }
  if (millis() - p.idleMs < p.gapMs) return false;
  if (p.at == 0) {
    if (millis() - p.passMs < p.periodMs) return false;   // not time yet
    p.passMs = millis();
  }
  PollItem &it = p.item[p.at];
  Device   &d  = p.dev[it.dev];
  // A failed device gets one try every RETRY_MS, not one per item.
  bool skip = !it.enabled || (d.failed && millis() - d.retryMs < RETRY_MS);
  if (skip) { pollerNext(p); return false; }
  uint8_t  pdu[MB_PDU_MAX];
  uint16_t n = (it.fc == FC_WRITE_REGS)
               ? mbWriteRegsReq(pdu, it.addr, it.qty, it.data)
               : mbReadReq(pdu, it.fc, it.addr, it.qty);
  rtuRequest(c, d.id, pdu, n);
  p.busy = true;
  return true;
}

inline void pollerPrint(const Poller &p, uint8_t devN) {
  for (uint8_t i = 0; i < devN; i++) {
    const Device &d = p.dev[i];
    Serial.print(d.name);
    Serial.print(F(" id "));       Serial.print(d.id);
    Serial.print(d.failed ? F("  FAILED") : F("  ok"));
    Serial.print(F("  good "));    Serial.print(d.ok);
    Serial.print(F("  errors "));  Serial.println(d.errors);
  }
  Serial.print(F("pass ms "));
  Serial.println(p.passTook);
}

#endif
