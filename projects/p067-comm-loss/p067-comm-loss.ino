// p067-comm-loss: the client of Project 59, made ready for the day a
// device stops answering. It marks old data as old, stops waiting on
// a dead device every pass, sends the station a heartbeat, and sends
// the drive a stop when it no longer knows what the station wants.
// 101 Arduino SCADA Projects, Project 67. Board: Uno R4 WiFi.
// Devices: address 1 the station (p057-rtu-server), address 2 the
//   drive (p059-drive-sim).
// Console: "st" scores; "v" values, with STALE on old ones;
//   "watch <seconds>" set the station's client watch (0 = off);
//   "beat 0" stop sending the heartbeat, "beat 1" send it again;
//   "drst" reset a drive fault.
// Copy bench.h, modbus.h, mbrtu.h, and poller.h from lib/Bench.
#include "config.h"
#include "bench.h"
#include "modbus.h"
#include "mbrtu.h"
#include "poller.h"

RtuPort   port;
RtuClient client = { &port, 300, RTU_IDLE };

enum { STATION, DRIVE, DEV_N };
Device dev[DEV_N] = {
  { 1, "RTU-1"   },
  { 2, "VFD-101" },
};

uint16_t stn[30], drv[7], cmd[2], beat[1], watch[1];
enum { IT_STN, IT_DRV, IT_CMD, IT_BEAT, IT_WATCH, ITEM_N };
PollItem items[ITEM_N] = {
  // device   function         address  count  data   enabled
  { STATION,  FC_READ_INPUT,   0,       30,    stn,   true  },
  { DRIVE,    FC_READ_INPUT,   0,       7,     drv,   true  },
  { DRIVE,    FC_WRITE_REGS,   0,       2,     cmd,   true  },
  { STATION,  FC_WRITE_REGS,   6,       1,     beat,  true  },
  { STATION,  FC_WRITE_REGS,   7,       1,     watch, false },
};
uint8_t watchPasses = 0, resetPasses = 0;

void onPass() {
  beat[0]++;                                   // proof this client is alive
  // The drive runs only on fresh orders. If the station cannot be
  // read, nobody knows whether P-101 should run: send stop.
  uint16_t speed = stn[28];
  bool run = !deviceStale(dev[STATION]) && speed > 0;
  cmd[0] = run ? 1 : 0;
  cmd[1] = run ? speed : 0;
  if (resetPasses) {                           // bit 7, with run off
    cmd[0] = 0x80;
    resetPasses--;
  }
  if (watchPasses && --watchPasses == 0) items[IT_WATCH].enabled = false;
}

Poller poller = { &client, dev, items, ITEM_N, 1000, 20, onPass };

void age(const Device &d) {
  if (deviceStale(d)) {
    Serial.print(F("STALE "));
    Serial.print((millis() - d.lastOkMs) / 1000);
    Serial.print(F(" s  "));
  }
}

bool appCommand(char *c) {
  if (strcmp(c, "st") == 0) { pollerPrint(poller, DEV_N); return true; }
  if (strcmp(c, "v") == 0) {
    age(dev[STATION]);
    Serial.print(F("LT_100 "));       Serial.print((int16_t)stn[6] / 100.0, 2);
    Serial.print(F(" ft  SC_101 "));  Serial.print(stn[28] / 10.0, 1);
    Serial.print(F(" Hz  status 0x")); Serial.print(stn[4], HEX);
    Serial.print(F("  client age "));  Serial.println(stn[29]);
    age(dev[DRIVE]);
    Serial.print(F("drive out "));    Serial.print(drv[3] / 10.0, 1);
    Serial.print(F(" Hz  status 0x")); Serial.print(drv[2], HEX);
    Serial.print(F("  fault "));      Serial.println(drv[5]);
    return true;
  }
  if (strncmp(c, "watch ", 6) == 0) {
    watch[0] = atoi(c + 6);
    items[IT_WATCH].enabled = true;
    watchPasses = 2;
    return true;
  }
  if (strncmp(c, "beat ", 5) == 0) { items[IT_BEAT].enabled = atoi(c + 5); return true; }
  if (strcmp(c, "drst") == 0)      { resetPasses = 2; return true; }
  return false;
}

void setup() {
  Serial1.begin(MB_BAUD);
  rtuBegin(port, Serial1, RS485_DE, MB_BAUD);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  pollerStep(poller);
  pollConsole();
}
