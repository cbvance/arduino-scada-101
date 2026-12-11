// retain.h - keeping a small record through a power loss, in EEPROM.
// 101 Arduino SCADA Projects, Part VIII. Works on the Uno R3 and the
// Uno R4, whose "EEPROM" is a part of its flash memory.
//
// Three things can go wrong with a kept value, and this file answers
// each.
//   The memory was never written, or holds something else.
//       -> a mark, a version, a length, and a check (CRC) on every
//          record. A record that fails any of them is not used.
//   The power fails while the record is being written.
//       -> two copies, written in turn. The one being written may be
//          lost; the other is whole. The newer whole one is used.
//   The memory wears out. Each byte is good for about 100,000 writes.
//       -> a byte is written only if it will change, the caller
//          saves only when a value has changed, and retainWrites
//          counts what has been spent.
//
// A record is: mark (2) version (1) length (1) serial (4) data (n)
// CRC (2). Two of them, one after the other, from address "base".
#ifndef RETAIN_H
#define RETAIN_H
#include <EEPROM.h>

const uint16_t RETAIN_MARK = 0x5046;   // "PF"
const uint8_t  RETAIN_HEAD = 8, RETAIN_MAX = 32;
uint32_t retainWrites = 0;             // bytes actually written
uint32_t retainSerial = 0;             // of the record in use

inline uint16_t retainCrc(const uint8_t *p, uint8_t n) {
  uint16_t crc = 0xFFFF;
  while (n--) {
    crc ^= *p++;
    for (uint8_t i = 0; i < 8; i++) crc = (crc & 1) ? (crc >> 1) ^ 0xA001 : crc >> 1;
  }
  return crc;
}
inline void retainPut(int addr, uint8_t v) {
  if (EEPROM.read(addr) == v) return;  // no change: no wear
  EEPROM.write(addr, v);
  retainWrites++;
}

// Reads copy 0 or 1 into buf. True if it is whole and of this kind.
inline bool retainReadCopy(int base, uint8_t copy, uint8_t version, uint8_t len,
                           uint8_t *buf, uint32_t &serial) {
  uint8_t  rec[RETAIN_HEAD + RETAIN_MAX + 2];
  uint8_t  size = RETAIN_HEAD + len + 2;
  int      addr = base + copy * size;
  for (uint8_t i = 0; i < size; i++) rec[i] = EEPROM.read(addr + i);
  if (rec[0] != (RETAIN_MARK & 0xFF) || rec[1] != (RETAIN_MARK >> 8)) return false;
  if (rec[2] != version || rec[3] != len) return false;
  uint16_t crc = retainCrc(rec, RETAIN_HEAD + len);
  if (rec[size - 2] != (crc & 0xFF) || rec[size - 1] != (crc >> 8)) return false;
  serial = (uint32_t)rec[4] | (uint32_t)rec[5] << 8 | (uint32_t)rec[6] << 16 | (uint32_t)rec[7] << 24;
  memcpy(buf, rec + RETAIN_HEAD, len);
  return true;
}

// Loads the newer whole copy into data. False: there is none, and
// data is untouched, so the caller keeps its defaults.
inline bool retainLoad(int base, uint8_t version, void *data, uint8_t len) {
  uint8_t  scratch[RETAIN_MAX];
  uint32_t sa = 0, sb = 0;
  if (len > RETAIN_MAX) return false;
  bool okA = retainReadCopy(base, 0, version, len, scratch, sa);
  bool okB = retainReadCopy(base, 1, version, len, scratch, sb);
  if (!okA && !okB) return false;
  bool useB = okB && (!okA || sb > sa);
  retainReadCopy(base, useB ? 1 : 0, version, len, (uint8_t *)data, retainSerial);
  return true;
}

// Saving. The record is built once, over the older copy, and then
// written a byte at a time, one byte each call of retainStep(), so
// that a scan is never held for more than one EEPROM write (about
// 3.4 ms on the Uno R3). The newer copy is not touched, so a power
// failure part way costs one change, never the lot.
uint8_t retainRec[RETAIN_HEAD + RETAIN_MAX + 2];
uint8_t retainSize = 0, retainAt = 0;  // at == size: nothing in hand
int     retainAddr = 0;

inline bool retainBusy() { return retainAt < retainSize; }

inline bool retainSaveBegin(int base, uint8_t version, const void *data, uint8_t len) {
  uint8_t  scratch[RETAIN_MAX];
  uint32_t sa = 0, sb = 0;
  if (len > RETAIN_MAX || retainBusy()) return false;
  bool okA = retainReadCopy(base, 0, version, len, scratch, sa);
  bool okB = retainReadCopy(base, 1, version, len, scratch, sb);
  uint8_t  target = (!okA) ? 0 : (!okB) ? 1 : (sa <= sb ? 0 : 1);
  uint32_t serial = (sa > sb ? sa : sb) + 1;
  uint8_t *rec = retainRec;
  retainSize = RETAIN_HEAD + len + 2;
  rec[0] = RETAIN_MARK & 0xFF;
  rec[1] = RETAIN_MARK >> 8;
  rec[2] = version;
  rec[3] = len;
  rec[4] = serial;
  rec[5] = serial >> 8;
  rec[6] = serial >> 16;
  rec[7] = serial >> 24;
  memcpy(rec + RETAIN_HEAD, data, len);
  uint16_t crc = retainCrc(rec, RETAIN_HEAD + len);
  rec[retainSize - 2] = crc & 0xFF;
  rec[retainSize - 1] = crc >> 8;
  retainAddr = base + target * retainSize;
  retainAt = 0;
  retainSerial = serial;
  return true;
}
// Call every scan. Writes at most one byte. True when one was written.
inline bool retainStep() {
  while (retainBusy()) {
    uint8_t  i = retainAt++;
    uint32_t before = retainWrites;
    retainPut(retainAddr + i, retainRec[i]);
    if (retainWrites != before) return true;
  }
  return false;
}
// All at once, for a sketch that can spare the time.
inline bool retainSave(int base, uint8_t version, const void *data, uint8_t len) {
  if (!retainSaveBegin(base, version, data, len)) return false;
  while (retainBusy()) retainStep();
  return true;
}

#endif
