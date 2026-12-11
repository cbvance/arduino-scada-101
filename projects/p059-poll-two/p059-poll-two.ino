// p059-poll-two: one client, two servers, one cable. The client
// works through a list: read the station, read the drive, write the
// drive. It carries the speed reference from the station to the
// drive, which is how P-101 comes to be commanded over Modbus.
// 101 Arduino SCADA Projects, Project 59. Board: Uno R4 WiFi.
// Devices: address 1 the station (p057-rtu-server), address 2 the
//   drive (p059-drive-sim).
// Console: "st" scores for each device; "v" the values.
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

uint16_t stn[30];            // station input registers 0 to 29
uint16_t drv[7];             // drive input registers 0 to 6
uint16_t cmd[2];             // drive holding registers 0 and 1

PollItem items[] = {
  // device   function         address  count  data  enabled
  { STATION,  FC_READ_INPUT,   0,       30,    stn,  true },
  { DRIVE,    FC_READ_INPUT,   0,       7,     drv,  true },
  { DRIVE,    FC_WRITE_REGS,   0,       2,     cmd,  true },
};

// After every pass: work out what to send the drive next time.
void onPass() {
  uint16_t speed = stn[28];                    // 0 when P-101 is stopped
  bool run = !deviceStale(dev[STATION]) && speed > 0;
  cmd[0] = run ? 1 : 0;
  cmd[1] = run ? speed : 0;
}

Poller poller = { &client, dev, items, 3, 1000, 20, onPass };

bool appCommand(char *c) {
  if (strcmp(c, "st") == 0) { pollerPrint(poller, DEV_N); return true; }
  if (strcmp(c, "v") == 0) {
    Serial.print(F("LT_100 "));       Serial.print((int16_t)stn[6] / 100.0, 2);
    Serial.print(F(" ft  P101 state ")); Serial.print(stn[10]);
    Serial.print(F("  SC_101 "));     Serial.print(stn[28] / 10.0, 1);
    Serial.println(F(" Hz"));
    Serial.print(F("drive out "));    Serial.print(drv[3] / 10.0, 1);
    Serial.print(F(" Hz  "));         Serial.print(drv[4] / 10.0, 1);
    Serial.print(F(" A  status 0x")); Serial.print(drv[2], HEX);
    Serial.print(F("  fault "));      Serial.println(drv[5]);
    return true;
  }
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
