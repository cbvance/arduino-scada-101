// site.h - GW-1 as the master of the Pecan Flat site: three devices
// on one cable, one interlock between two of them, one list of
// alarms, and a register map of its own through which a SCADA system
// sees all of that.
// 101 Arduino SCADA Projects, Part X. For the Uno R4 WiFi. Include
// after modbus.h, net.h, mbrtu.h, and poller.h, and before mbserver.h
// is used. It takes the place of gwmap.h.
//
// THE REGISTER MAP OF GW-1 (unit 255), version 2
// INPUT REGISTERS
//   0 device type, 1100     1 firmware, 200      2 map version, 2
//   3 heartbeat, counts seconds
//   4-5 up time, seconds, 32-bit unsigned, high word first
//   6 WiFi signal, dBm, signed
//   7 TCP requests answered     8 TCP connections dropped
//   9 serial requests answered 10 serial requests that failed
//  11 RTU-1 link: 0 answering, 1 FAILED, 2 never heard
//  12 RTU-1 seconds since its last answer
//  13, 14 the same for VFD-101     15, 16 the same for RTU-2
//  17 IL-1 state: 0 clear, 1 TRIPPED, 2 tank unknown, 3 BYPASSED
//  18 IL-1 trips since start      19 the last poll pass, ms
//  20 seconds since the SCADA heartbeat changed (65535: never)
//  21 alarms present, one bit each    22 alarms not acknowledged
//  23 callout state (Project 100): 0 idle, 1 CALLING, 2 no dialer
//  24 callouts since start
// HOLDING REGISTERS
//   0 SCADA heartbeat: write a changing number
//   1 IL-1 bypass: 1 bypassed. An alarm for as long as it is.
//   2 acknowledge: write an alarm number, 1 to 16, or 255 for all.
//     Reads back 0.
// DISCRETE INPUTS   0 network up   1 IL-1 asking for the inhibit
#ifndef SITE_H
#define SITE_H

#ifndef MASTER_WATCH_S
#define MASTER_WATCH_S 10              // the station gives the master this long
#endif
#ifndef IL1_ON_SILENCE
#define IL1_ON_SILENCE 0               // tank silent: 0 keep pumping, 1 inhibit
#endif
#ifndef SCADA_WATCH_S
#define SCADA_WATCH_S 30
#endif

RtuPort   port;
RtuClient client = { &port, 300, RTU_IDLE };

enum { STATION, DRIVE, TANK, DEV_N };
Device dev[DEV_N] = {
  { 1, "RTU-1"   },
  { 2, "VFD-101" },
  { 3, "RTU-2"   },
};

// The station answers at most 32 registers at a time, so its 36 are
// read in two requests. up[] goes to the station every pass: the
// master's heartbeat, the watch time, and the inhibit.
uint16_t stn[36], tnk[12], drv[7], cmd[2], up[3];
PollItem items[] = {
  // device   function         address  count  data      enabled
  { STATION,  FC_READ_INPUT,   0,       30,    stn,      true },
  { STATION,  FC_READ_INPUT,   30,      6,     stn + 30, true },
  { TANK,     FC_READ_INPUT,   0,       12,    tnk,      true },
  { STATION,  FC_WRITE_REGS,   6,       3,     up,       true },
  { DRIVE,    FC_READ_INPUT,   0,       7,     drv,      true },
  { DRIVE,    FC_WRITE_REGS,   0,       2,     cmd,      true },
};
const uint8_t ITEM_N = sizeof(items) / sizeof(items[0]);

// ----------------------------------------------------- the gateway's own
const uint16_t GW_IR = 25, GW_HR = 3;
uint16_t gwHold[GW_HR] = { 0, 0, 0 };
uint16_t gwHeartbeat = 0;
uint16_t gwTcpOk = 0, gwTcpDrops = 0, gwRtuOk = 0, gwRtuFail = 0;
uint16_t scadaBeat = 0, scadaAge = 65535;
uint8_t  calloutState = 0;             // Project 100 sets these two
uint16_t calloutCount = 0;

// -------------------------------------------------------------- alarms
enum AlState : uint8_t { AL_NORMAL, AL_UNACK, AL_ACKED, AL_CLEARED_UNACK };
struct SiteAlarm {
  const char *tag;
  const char *text;
  uint8_t     priority;      // 1 act now, 2 act soon, 3 be aware
  AlState     state;
  bool        present;
  uint32_t    sinceS;        // up time when it last became present
  uint16_t    count;
};
enum { A_RTU1, A_RTU2, A_VFD, A_LSH, A_LAH, A_LAL, A_P101, A_P102, A_FLOATS,
       A_LSHH200, A_LAH200, A_LT200, A_IL1, A_BYPASS, A_SCADA, A_DIALER, ALARM_N };
SiteAlarm alarm[ALARM_N] = {
  // tag         text                  priority
  { "RTU-1",    "NO ANSWER",           1 },
  { "RTU-2",    "NO ANSWER",           2 },
  { "VFD-101",  "NO ANSWER",           3 },
  { "LSH-100",  "WET WELL HIGH FLOAT", 1 },
  { "LAH-100",  "WET WELL HIGH",       2 },
  { "LAL-100",  "WET WELL LOW",        2 },
  { "P-101",    "FAULT",               2 },
  { "P-102",    "FAULT",               2 },
  { "LIC-100",  "ON FLOAT BACKUP",     2 },
  { "LSHH-200", "TANK HIGH-HIGH FLOAT", 1 },
  { "LAH-200",  "TANK HIGH",           2 },
  { "LT-200",   "BAD SIGNAL",          2 },
  { "IL-1",     "PUMPS INHIBITED",     2 },
  { "IL-1",     "BYPASSED",            2 },
  { "SCADA",    "NOT WATCHING",        3 },
  { "CALLOUT",  "NO DIALER",           2 },
};
void (*alarmEvent)(uint8_t i, const char *what) = nullptr;

inline void alarmSay(uint8_t i, const char *what) {
  Serial.print(what);               Serial.print(F("  "));
  Serial.print(alarm[i].tag);       Serial.print(' ');
  Serial.println(alarm[i].text);
  if (alarmEvent) alarmEvent(i, what);
}
inline void alarmSet(uint8_t i, bool present) {
  SiteAlarm &a = alarm[i];
  if (present == a.present) return;
  a.present = present;
  if (present) {
    a.sinceS = millis() / 1000;
    a.count++;
    a.state = AL_UNACK;
    alarmSay(i, "ALARM  ");
  } else {
    a.state = (a.state == AL_ACKED) ? AL_NORMAL : AL_CLEARED_UNACK;
    alarmSay(i, "CLEARED");
  }
}
// One alarm, or all of them with i = 255. Returns how many it acknowledged.
inline uint8_t alarmAck(uint8_t i) {
  uint8_t n = 0;
  for (uint8_t k = 0; k < ALARM_N; k++) {
    if (i != 255 && i != k) continue;
    SiteAlarm &a = alarm[k];
    if (a.state == AL_UNACK)              a.state = AL_ACKED;
    else if (a.state == AL_CLEARED_UNACK) a.state = AL_NORMAL;
    else continue;
    n++;
    alarmSay(k, "ACK    ");
  }
  return n;
}
inline uint16_t alarmBits(bool unacked) {
  uint16_t w = 0;
  for (uint8_t k = 0; k < ALARM_N; k++) {
    const SiteAlarm &a = alarm[k];
    bool on = unacked ? (a.state == AL_UNACK || a.state == AL_CLEARED_UNACK) : a.present;
    if (on) w |= 1 << k;
  }
  return w;
}

// ----------------------------------------------------------- interlock
// IL-1: the lift station pumps into tank T-200. When the tank is high
// the pumps are inhibited. The tank says so in two ways that do not
// depend on each other: the level alarm LAH_200 and the float
// LSHH_200. Either one trips IL-1.
enum IlState : uint8_t { IL_CLEAR, IL_TRIPPED, IL_UNKNOWN, IL_BYPASSED };
const char *const IL_NAME[] = { "clear", "TRIPPED", "TANK UNKNOWN", "BYPASSED" };
IlState  il1 = IL_CLEAR;
uint16_t il1Trips = 0;
uint16_t masterBeat = 0;

inline bool il1Asks() {
  return il1 == IL_TRIPPED || (il1 == IL_UNKNOWN && IL1_ON_SILENCE);
}

inline void il1Eval() {
  bool heard = !deviceStale(dev[TANK]);
  bool high  = heard && ((tnk[5] & 0x0001) || (tnk[4] & 0x0001));
  IlState now = gwHold[1] ? IL_BYPASSED : high ? IL_TRIPPED
              : !heard ? IL_UNKNOWN : IL_CLEAR;
  if (now != il1) {
    Serial.print(F("IL-1 "));
    Serial.println(IL_NAME[now]);
    if (now == IL_TRIPPED) il1Trips++;
    il1 = now;
  }
}

// After every pass: the interlock, what goes to the station and the
// drive on the next pass, and the alarms.
inline void siteOnPass() {
  il1Eval();
  up[0] = ++masterBeat;
  up[1] = MASTER_WATCH_S;
  up[2] = il1Asks() ? 1 : 0;

  bool stnStale = deviceStale(dev[STATION]);
  uint16_t speed = stn[28];
  bool run = !stnStale && speed > 0;
  cmd[0] = run ? 1 : 0;
  cmd[1] = run ? speed : 0;

  bool tnkStale = deviceStale(dev[TANK]);
  alarmSet(A_RTU1, stnStale);
  alarmSet(A_RTU2, tnkStale);
  alarmSet(A_VFD,  deviceStale(dev[DRIVE]));
  // While a device is silent its own alarms are left as they were:
  // nothing is known, so nothing is changed.
  if (!stnStale) {
    uint16_t w = stn[5];
    alarmSet(A_LAH,    w & (1 << 0));
    alarmSet(A_LAL,    w & (1 << 1));
    alarmSet(A_P101,   w & (1 << 2));
    alarmSet(A_P102,   w & (1 << 3));
    alarmSet(A_FLOATS, w & (1 << 4));
    alarmSet(A_LSH,    w & (1 << 5));
    alarmSet(A_IL1,    stn[4] & (1 << 15));    // in force at the station
  }
  if (!tnkStale) {
    uint16_t w = tnk[5];
    alarmSet(A_LAH200,  w & (1 << 0));
    alarmSet(A_LSHH200, w & (1 << 1));
    alarmSet(A_LT200,   w & (1 << 3));
  }
  alarmSet(A_BYPASS, gwHold[1] != 0);
}

// Call from a 1000 ms task.
inline void siteEverySecond() {
  gwHeartbeat++;
  if (gwHold[0] != scadaBeat) { scadaBeat = gwHold[0]; scadaAge = 0; }
  else if (scadaAge < 65534)  scadaAge++;
  // Only a SCADA system that has once been there can be missed.
  alarmSet(A_SCADA, scadaAge != 65535 && scadaAge > SCADA_WATCH_S);
}

Poller poller = { &client, dev, items, ITEM_N, 1000, 20, siteOnPass };

inline void siteBegin() {
  Serial1.begin(MB_BAUD);
  rtuBegin(port, Serial1, RS485_DE, MB_BAUD);
}

// ------------------------------------------------- the map of unit 255
inline uint16_t linkState(const Device &d) {
  return d.failed ? 1 : d.ok == 0 ? 2 : 0;
}
inline uint16_t linkAge(const Device &d) {
  if (d.ok == 0) return 65535;
  uint32_t s = (millis() - d.lastOkMs) / 1000;
  return s > 65534 ? 65534 : s;
}

bool mbGetReg(MbTable t, uint16_t a, uint16_t &v) {
  if (t == T_HOLDING) {
    if (a >= GW_HR) return false;
    v = (a == 2) ? 0 : gwHold[a];
    return true;
  }
  if (t != T_INPUT || a >= GW_IR) return false;
  uint32_t upS = millis() / 1000;
  switch (a) {
    case 0:  v = 1100;          break;
    case 1:  v = 200;           break;
    case 2:  v = 2;             break;
    case 3:  v = gwHeartbeat;   break;
    case 4:  v = upS >> 16;     break;
    case 5:  v = upS & 0xFFFF;  break;
#if defined(NET_ETHERNET)
    case 6:  v = 0;             break;
#else
    case 6:  v = (uint16_t)(int16_t)WiFi.RSSI(); break;
#endif
    case 7:  v = gwTcpOk;       break;
    case 8:  v = gwTcpDrops;    break;
    case 9:  v = gwRtuOk;       break;
    case 10: v = gwRtuFail;     break;
    case 11: v = linkState(dev[STATION]); break;
    case 12: v = linkAge(dev[STATION]);   break;
    case 13: v = linkState(dev[DRIVE]);   break;
    case 14: v = linkAge(dev[DRIVE]);     break;
    case 15: v = linkState(dev[TANK]);    break;
    case 16: v = linkAge(dev[TANK]);      break;
    case 17: v = il1;           break;
    case 18: v = il1Trips;      break;
    case 19: v = poller.passTook; break;
    case 20: v = scadaAge;      break;
    case 21: v = alarmBits(false); break;
    case 22: v = alarmBits(true);  break;
    case 23: v = calloutState;  break;
    default: v = calloutCount;  break;
  }
  return true;
}

bool mbGetBit(MbTable t, uint16_t a, bool &v) {
  if (t != T_DISCRETE || a > 1) return false;
  v = (a == 0) ? netUp() : il1Asks();
  return true;
}

uint16_t gwStage[GW_HR];
void mbBeginWrite() {
  gwStage[0] = gwHold[0];
  gwStage[1] = gwHold[1];
  gwStage[2] = 0;
}
uint8_t mbSetReg(uint16_t a, uint16_t v) {
  if (a >= GW_HR) return EX_ADDRESS;
  gwStage[a] = v;
  return EX_NONE;
}
uint8_t mbSetCoil(uint16_t a, bool v) { return EX_ADDRESS; }
uint8_t mbCommit() {
  if (gwStage[1] > 1) return EX_VALUE;
  if (gwStage[2] != 0 && gwStage[2] != 255 && gwStage[2] > ALARM_N) return EX_VALUE;
  gwHold[0] = gwStage[0];
  if (gwStage[1] != gwHold[1]) {
    gwHold[1] = gwStage[1];
    Serial.println(gwHold[1] ? F("IL-1 BYPASS SET from the network") : F("IL-1 BYPASS REMOVED from the network"));
  }
  if (gwStage[2]) alarmAck(gwStage[2] == 255 ? 255 : gwStage[2] - 1);
  return EX_NONE;
}

// ------------------------------------------------------------- printing
inline void sitePrint() {
  pollerPrint(poller, DEV_N);
  Serial.print(F("LT_100 "));    Serial.print(mbFloat(stn[18], stn[19]), 2);
  Serial.print(F(" ft  P101 ")); Serial.print(stn[10]);
  Serial.print(F("  P102 "));    Serial.print(stn[12]);
  Serial.print(F("  held "));    Serial.println(stn[30]);
  Serial.print(F("LT_200 "));    Serial.print(mbFloat(tnk[8], tnk[9]), 2);
  Serial.print(F(" ft  quality ")); Serial.print(tnk[7]);
  Serial.print(F("  LSHH "));    Serial.println(tnk[4] & 1);
  Serial.print(F("IL-1 "));      Serial.print(IL_NAME[il1]);
  Serial.print(F("  asking "));  Serial.print(il1Asks() ? F("YES") : F("no"));
  Serial.print(F("  in force at RTU-1 "));
  Serial.print((stn[4] & 0x8000) ? F("YES") : F("no"));
  Serial.print(F("  trips "));   Serial.println(il1Trips);
}
inline void alarmPrint() {
  uint8_t n = 0;
  for (uint8_t k = 0; k < ALARM_N; k++) {
    const SiteAlarm &a = alarm[k];
    if (a.state == AL_NORMAL) continue;
    n++;
    Serial.print(k + 1);  Serial.print(k < 9 ? F("  ") : F(" "));
    Serial.print(a.state == AL_UNACK ? '*' : a.state == AL_CLEARED_UNACK ? '-' : ' ');
    Serial.print(F(" P"));  Serial.print(a.priority);
    Serial.print(' ');      Serial.print(a.tag);
    Serial.print(' ');      Serial.print(a.text);
    Serial.print(F("  x")); Serial.println(a.count);
  }
  if (!n) Serial.println(F("no alarms"));
}

#endif
