// edge.h - GW-1 as an edge node: it polls the station and the drive
// over Modbus, as in Project 67, and turns the registers into named
// tags with values. Every project of Part VII that reports Pecan
// Flat starts from this file. Include after poller.h.
#ifndef EDGE_H
#define EDGE_H

RtuPort   port;
RtuClient client = { &port, 300, RTU_IDLE };

enum { STATION, DRIVE, DEV_N };
Device dev[DEV_N] = {
  { 1, "RTU1"   },
  { 2, "VFD101" },
};

uint16_t stn[30], sp[8], drv[7], cmd[2], wr[1];
enum { IT_STN, IT_SP, IT_DRV, IT_CMD, IT_WRITE, ITEM_N };
PollItem items[ITEM_N] = {
  // device   function          address  count  data  enabled
  { STATION,  FC_READ_INPUT,    0,       30,    stn,  true  },
  { STATION,  FC_READ_HOLDING,  0,       8,     sp,   true  },
  { DRIVE,    FC_READ_INPUT,    0,       7,     drv,  true  },
  { DRIVE,    FC_WRITE_REGS,    0,       2,     cmd,  true  },
  { STATION,  FC_WRITE_REGS,    0,       1,     wr,   false },  // on demand
};

// ---------------------------------------------------------------- tags
enum TagKind : uint8_t { K_FLOAT, K_INT, K_BOOL };
struct Tag {
  const char *name;
  uint8_t     dev;
  TagKind     kind;
  float       deadband;      // report when it has moved this far
  int8_t      writeReg;      // holding register to write, or -1
  double      value;
  double      sent;          // the value last reported
  bool        reported;
};

enum { T_LT, T_LTQ, T_FT, T_FTQ, T_P101, T_P102, T_ALARMS, T_XA, T_TOTAL,
       T_SPLEAD, T_SPLAG, T_SPSTOP, T_VFDHZ, T_VFDFAULT, TAG_N };
Tag tag[TAG_N] = {
  // name               device   kind     deadband  write
  { "LT_100",           STATION, K_FLOAT, 0.05,     -1 },
  { "LT_100_Quality",   STATION, K_INT,   0,        -1 },
  { "FT_100",           STATION, K_FLOAT, 5.0,      -1 },
  { "FT_100_Quality",   STATION, K_INT,   0,        -1 },
  { "P101_State",       STATION, K_INT,   0,        -1 },
  { "P102_State",       STATION, K_INT,   0,        -1 },
  { "Alarms",           STATION, K_INT,   0,        -1 },
  { "XA_100",           STATION, K_BOOL,  0,        -1 },
  { "FQ_100_Total",     STATION, K_INT,   10,       -1 },
  { "SP_LeadStart",     STATION, K_FLOAT, 0,        0  },
  { "SP_LagStart",      STATION, K_FLOAT, 0,        1  },
  { "SP_Stop",          STATION, K_FLOAT, 0,        2  },
  { "Output",           DRIVE,   K_FLOAT, 0.5,      -1 },
  { "Fault",            DRIVE,   K_INT,   0,        -1 },
};

// Registers to engineering values. Called after every pass.
inline void edgeRefresh() {
  tag[T_LT].value       = mbFloat(stn[18], stn[19]);
  tag[T_LTQ].value      = stn[7];
  tag[T_FT].value       = mbFloat(stn[20], stn[21]);
  tag[T_FTQ].value      = stn[9];
  tag[T_P101].value     = stn[10];
  tag[T_P102].value     = stn[12];
  tag[T_ALARMS].value   = stn[5];
  tag[T_XA].value       = stn[5] != 0;
  tag[T_TOTAL].value    = mbU32(stn[16], stn[17]);
  tag[T_SPLEAD].value   = sp[0] / 100.0;
  tag[T_SPLAG].value    = sp[1] / 100.0;
  tag[T_SPSTOP].value   = sp[2] / 100.0;
  tag[T_VFDHZ].value    = drv[3] / 10.0;
  tag[T_VFDFAULT].value = drv[5];
}

// Report by exception: true when a tag has moved past its deadband
// since it was last reported, or has never been reported.
inline bool tagChanged(const Tag &t) {
  if (!t.reported) return true;
  double d = t.value - t.sent;
  if (d < 0) d = -d;
  return t.deadband > 0 ? d >= t.deadband : d != 0;
}
inline void tagMark(Tag &t) {
  t.sent = t.value;
  t.reported = true;
}
inline void tagForget(uint8_t device) {            // report all again
  for (uint8_t i = 0; i < TAG_N; i++) if (tag[i].dev == device) tag[i].reported = false;
}
inline int8_t tagFind(const char *name) {
  for (uint8_t i = 0; i < TAG_N; i++) if (strcmp(tag[i].name, name) == 0) return i;
  return -1;
}
// A number as text, without relying on printf for floats, which
// some boards leave out. decimals is 0 to 3.
inline void numText(char *buf, uint8_t size, double v, uint8_t decimals) {
  unsigned long scale = 1;
  for (uint8_t i = 0; i < decimals; i++) scale *= 10;
  double r = v < 0 ? -v : v;
  unsigned long whole = (unsigned long)r;
  unsigned long frac  = (unsigned long)((r - whole) * scale + 0.5);
  if (frac >= scale) { whole++; frac -= scale; }
  int n = snprintf(buf, size, "%s%lu", v < 0 ? "-" : "", whole);
  if (decimals == 0 || n < 0 || n + decimals + 2 > size) return;
  buf[n++] = '.';
  for (unsigned long d = scale / 10; d >= 1; d /= 10) buf[n++] = '0' + (frac / d) % 10;
  buf[n] = '\0';
}
inline void tagText(const Tag &t, char *buf, uint8_t size) {
  numText(buf, size, t.value, t.kind == K_FLOAT ? 2 : 0);
}
inline void tagPrintValue(const Tag &t) {
  if (t.kind == K_FLOAT) Serial.print(t.value, 2);
  else                   Serial.print((long)t.value);
}

// -------------------------------------------------------------- writes
// One setpoint write at a time, sent on the next pass. The station
// has the last word: it may refuse with an exception.
int8_t   writeTag = -1;
uint32_t writeMs  = 0;
const uint32_t WRITE_LIFE_MS = 5000;   // a command does not keep
void (*edgeWriteDone)(uint8_t tagIndex, RtuResult result, uint8_t exception) = nullptr;

inline bool edgeWrite(uint8_t i, double value) {
  if (writeTag >= 0 || tag[i].writeReg < 0) return false;
  if (value < 0 || value > 655.35) return false;    // will not fit
  wr[0] = (uint16_t)(value * 100.0 + 0.5);
  items[IT_WRITE].addr    = tag[i].writeReg;
  items[IT_WRITE].enabled = true;
  writeTag = i;
  writeMs  = millis();
  return true;
}

// ------------------------------------------------------------ the pass
bool edgeFresh = false;      // set after each pass, cleared by the user

void edgeOnPass() {
  uint16_t speed = stn[28];
  bool run = !deviceStale(dev[STATION]) && speed > 0;
  cmd[0] = run ? 1 : 0;
  cmd[1] = run ? speed : 0;
  edgeRefresh();
  edgeFresh = true;
}

Poller poller = { &client, dev, items, ITEM_N, 1000, 20, edgeOnPass };

inline void edgeBegin() {
  Serial1.begin(MB_BAUD);
  rtuBegin(port, Serial1, RS485_DE, MB_BAUD);
}

// Call every scan.
inline void edgeStep() {
  uint8_t at   = poller.at;
  bool    busy = poller.busy;
  pollerStep(poller);
  if (busy && !poller.busy && at == IT_WRITE) {    // the write just ended
    items[IT_WRITE].enabled = false;
    uint8_t i = writeTag;
    writeTag = -1;
    if (edgeWriteDone) edgeWriteDone(i, client.state, client.exception);
  }
  // A write that could not be sent in time is thrown away. An order
  // that arrives minutes late, when the link returns, is a hazard.
  bool sending = poller.busy && poller.at == IT_WRITE;
  if (writeTag >= 0 && !sending && millis() - writeMs > WRITE_LIFE_MS) {
    items[IT_WRITE].enabled = false;
    uint8_t i = writeTag;
    writeTag = -1;
    if (edgeWriteDone) edgeWriteDone(i, RTU_TIMEOUT, 0);
  }
}

inline void edgePrint() {
  pollerPrint(poller, DEV_N);
  for (uint8_t i = 0; i < TAG_N; i++) {
    Serial.print(dev[tag[i].dev].name);
    Serial.print('/');
    Serial.print(tag[i].name);
    Serial.print(F(" = "));
    tagPrintValue(tag[i]);
    Serial.println(deviceStale(dev[tag[i].dev]) ? F("  STALE") : F(""));
  }
}

#endif
