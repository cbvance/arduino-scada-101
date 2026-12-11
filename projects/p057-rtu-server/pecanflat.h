// pecanflat.h - the Pecan Flat station program, as built in Part V,
// in one file: lead and lag control with float backup (Projects 45
// and 54), level alarms (50), flow total (51), run hours and starts
// (52). Part VI puts this program on a network. Include after
// station.h.
//
// Changed from Part V: D13 is no longer the heartbeat lamp and D11 is
// no longer the test pulse. The RS-485 port has both (see config.h).
// The heartbeat is now a register.
#ifndef PECANFLAT_H
#define PECANFLAT_H

Pump pump[2] = {
  { "P101", P_STOPPED, PF_NONE, false, 0 },
  { "P102", P_STOPPED, PF_NONE, false, 0 },
};

Duty duty = {
  8.0, 10.0, 4.0,                      // start lead, start lag, stop all
  0, false, false,
  { 2000, 0, false, false },
  { 5000, 0, false, false },
  { false, false },
};

AnaAlarm lah = { "LAH_100", true,  12.0, 0.5, { 3000, 0, false, false }, false, 0 };
AnaAlarm lal = { "LAL_100", false, 2.0,  0.5, { 3000, 0, false, false }, false, 0 };

Ton  lowLevel  = { 1000, 0, false, false };
Ton  goodAgain = { 10000, 0, false, false };
Ton  stagger   = { 5000, 0, false, false };
bool backup    = true;                 // float backup until level is proven
bool backupRun = false;

Totalizer total = { 0, 0.0 };          // gallons, from FT_100
uint32_t  runSec[2] = { 0, 0 };
uint16_t  starts[2] = { 0, 0 };
bool      wasCommanded[2] = { false, false };
bool      outOfService[2] = { false, false };   // set from the network

const uint16_t SPEED_DEFAULT = 450;    // 45.0 Hz
uint16_t speedRef   = SPEED_DEFAULT;   // Hz x 10, for the P-101 drive
uint16_t heartbeat  = 0;               // counts seconds, wraps at 65535
uint8_t  tick       = 0;

// The link to the client. The client writes a changing number to a
// register. If the number stops changing, the client is gone.
uint16_t clientBeat = 0;               // last value written
uint16_t commWindow = 0;               // seconds allowed; 0 = not watched
uint16_t commAge    = 0;               // seconds since it last changed
bool     commLost   = false;

inline void pfClientBeat(uint16_t v) {
  if (v != clientBeat) commAge = 0;
  clientBeat = v;
}

inline bool pfHealthy() {
  bool faults = pump[0].state == P_FAULT || pump[1].state == P_FAULT;
  return !backup && !faults && !DI[I_LSH].state && !lah.active
         && !lal.active && !commLost;
}

inline void pfReset() {
  pumpReset(pump[0]);
  pumpReset(pump[1]);
}

// As stationAnalogs() in station.h, without the lamp on D13.
inline void pfAnalogs() {
  for (uint8_t i = 0; i < AI_N; i++) {
    float mA = adsOk ? adsLoop_mA(i, STATION_SHUNT) : 0.0;
    LoopState now = loopCheck(mA, adsOk);
    LoopState s   = loopDebounce(loopMon[i], now);
    uint8_t   q   = loopQuality(s);
    if (q != Q_BAD && loopQuality(now) != Q_BAD) aiUpdate(AI[i], mA, q);
    else if (q == Q_BAD)                         aiHold(AI[i], mA);
  }
}

inline void pfEverySecond() {
  heartbeat++;
  for (uint8_t i = 0; i < 2; i++) {
    if (DI[i == 0 ? I_P101_RUN : I_P102_RUN].state) runSec[i]++;
  }
  if (commWindow == 0) {
    commAge  = 0;
    commLost = false;
  } else {
    if (commAge < 65535) commAge++;
    bool lost = commAge > commWindow;
    if (lost != commLost) {
      Serial.println(lost ? F("CLIENT LOST") : F("CLIENT BACK"));
      if (lost) speedRef = SPEED_DEFAULT;      // fall back to a known speed
    }
    commLost = lost;
  }
}

void control() {                       // 100 ms task
  pfAnalogs();
  bool low  = tonUpdate(lowLevel, DI[I_LSL].state);
  bool high = DI[I_LSH].state;
  bool avail0 = pump[0].state != P_FAULT && !outOfService[0];
  bool avail1 = pump[1].state != P_FAULT && !outOfService[1];
  bool automatic = stationMode() == MODE_AUTO;

  bool wasBackup = backup;
  if (!aiGood(LT))                            backup = true;
  else if (tonUpdate(goodAgain, aiGood(LT)))  backup = false;
  if (!aiGood(LT)) tonUpdate(goodAgain, false);
  if (backup != wasBackup) {
    Serial.println(backup ? F("LT_100 BAD: FLOAT BACKUP") : F("LT_100 GOOD: NORMAL CONTROL"));
    backupRun = false;
  }

  if (!automatic) {                    // Hand and Off are hardwired
    tonUpdate(stagger, false);
    backupRun = false;
    duty.runLead = duty.runLag = false;
    pump[0].request = pump[1].request = false;
  } else if (backup) {
    if (high) backupRun = true;
    if (low)  backupRun = false;
    bool second = tonUpdate(stagger, backupRun);
    pump[0].request = backupRun && avail0;
    pump[1].request = backupRun && avail1 && (second || !avail0);
  } else {
    tonUpdate(stagger, false);
    dutyStep(duty, AI[LT].value, avail0, avail1);
    pump[0].request = duty.want[0];
    pump[1].request = duty.want[1];
  }

  for (uint8_t i = 0; i < 2; i++) {
    bool commanded = (pump[i].state == P_STARTING || pump[i].state == P_RUNNING);
    if (commanded && low && !backup) pumpTrip(pump[i]);
    if (commanded && !wasCommanded[i]) starts[i]++;
    wasCommanded[i] = commanded;
  }

  doWrite(DO[O_P101], pumpStep(pump[0], DI[I_P101_RUN].state));
  doWrite(DO[O_P102], pumpStep(pump[1], DI[I_P102_RUN].state));

  alarmUpdate(lah, AI[LT].value, aiGood(LT));
  alarmUpdate(lal, AI[LT].value, aiGood(LT));
  if (aiGood(FT) && AI[FT].value >= 10.0) {    // 10 gpm cutoff
    totAdd(total, AI[FT].value / 600.0);       // gpm for 0.1 s
  }

  if (++tick >= 10) { tick = 0; pfEverySecond(); }
  doWrite(DO[O_ALARM], pfHealthy());   // K3 is held in while healthy
}

inline void pfPrint() {
  stationPrintLevel();
  Serial.print(F("FT_100 "));   Serial.print(AI[FT].value, 0);
  Serial.print(F(" gpm  total "));  Serial.print(total.whole);
  Serial.println(F(" gal"));
  Serial.println(backup ? F("control FLOAT BACKUP") : F("control NORMAL"));
  pumpPrint(pump[0]);
  pumpPrint(pump[1]);
  Serial.print(F("XA_100 "));
  Serial.println(pfHealthy() ? F("healthy") : F("ALARM"));
  Serial.print(F("client "));
  if (commWindow == 0) Serial.println(F("not watched"));
  else { Serial.print(commLost ? F("LOST ") : F("ok ")); Serial.print(commAge); Serial.println(F(" s")); }
}

#endif
