// p080-i2c-bus: several devices on one pair of wires inside the
// panel. A temperature and humidity sensor and the real time clock
// share the I2C bus. The sketch finds what is on the bus, reads the
// climate in the panel, and warns before water condenses in it.
// 101 Arduino SCADA Projects, Project 80. Board: Uno R4 WiFi.
// Wiring: SHT31 module and DS3231 module, each VCC -> 5 V (or 3.3 V
//   if the module asks for it), GND, SDA -> A4, SCL -> A5.
// Tags: TT_900 panel temperature, MT_900 humidity, TDP_900 dew point.
// Console: "st"; "scan" list every address that answers;
//   "free" clock a stuck bus free.
// Copy bench.h, net.h, secrets.h, clock.h, and ds3231.h from lib/Bench.
#include <Wire.h>
#include "config.h"
#include "bench.h"
#include "net.h"                   // clock.h asks for it
#include "clock.h"
#include "ds3231.h"

float    tempF = 0, humidity = 0, dewF = 0, clockF = 0;
bool     good = false, waiting = false, alarm = false, clockSeen = false;
uint32_t askedMs = 0;
uint16_t reads = 0, noAnswer = 0, badCrc = 0, recoveries = 0;

// The sensor adds a check byte to each value: CRC-8, polynomial 0x31,
// starting from 0xFF.
uint8_t crc8(const uint8_t *p, uint8_t n) {
  uint8_t crc = 0xFF;
  while (n--) {
    crc ^= *p++;
    for (uint8_t i = 0; i < 8; i++) crc = (crc & 0x80) ? (crc << 1) ^ 0x31 : crc << 1;
  }
  return crc;
}

// A device that lost its place can hold the data line low for ever.
// Nine clock pulses walk it to the end of its byte, and it lets go.
bool busStuck() {
  return digitalRead(SDA) == LOW;
}
void busFree() {
  for (uint8_t i = 0; i < 9; i++) {
    pinMode(SCL, OUTPUT);              // drive low
    digitalWrite(SCL, LOW);
    delayMicroseconds(5);
    pinMode(SCL, INPUT_PULLUP);        // release: the pull-up raises it
    delayMicroseconds(5);
  }
  Wire.begin();
  recoveries++;
}

void climate() {                       // 50 ms task
  if (!waiting) {
    static uint8_t tick = 0;
    if (++tick < 40) return;           // one reading every 2 s
    tick = 0;
    if (busStuck()) { noAnswer++; good = false; return; }
    Wire.beginTransmission(SHT_ADDR);
    Wire.write((uint8_t)0x24);         // one measurement, high repeatability
    Wire.write((uint8_t)0x00);
    if (Wire.endTransmission() != 0) { noAnswer++; good = false; return; }
    waiting = true;
    askedMs = millis();
    return;
  }
  if (millis() - askedMs < 20) return; // the measurement takes 15 ms
  waiting = false;
  uint8_t r[6];
  if (Wire.requestFrom((uint8_t)SHT_ADDR, (uint8_t)6) != 6) { noAnswer++; good = false; return; }
  for (uint8_t i = 0; i < 6; i++) r[i] = Wire.read();
  if (crc8(r, 2) != r[2] || crc8(r + 3, 2) != r[5]) { badCrc++; good = false; return; }
  float c  = -45.0 + 175.0 * (((uint16_t)r[0] << 8) | r[1]) / 65535.0;
  humidity = 100.0 * (((uint16_t)r[3] << 8) | r[4]) / 65535.0;
  // Dew point, by the Magnus formula.
  float g  = log(humidity / 100.0) + 17.62 * c / (243.12 + c);
  float dc = 243.12 * g / (17.62 - g);
  tempF = c * 9.0 / 5.0 + 32.0;
  dewF  = dc * 9.0 / 5.0 + 32.0;
  good  = true;
  reads++;
  bool now = tempF - dewF < DEW_MARGIN_F;
  if (now != alarm) Serial.println(now ? F("PANEL: CONDENSATION RISK") : F("PANEL: dry again"));
  alarm = now;
  clockSeen = rtcTemperatureF(clockF);  // a second opinion on temperature
}

Task tasks[] = { { 50, 0, climate } };

const char *nameOf(uint8_t a) {
  switch (a) {
    case 0x44: case 0x45: return "SHT31 temperature and humidity";
    case 0x48: return "ADS1115 converter";
    case 0x57: return "EEPROM on the clock module";
    case 0x60: case 0x62: return "MCP4725 converter";
    case 0x68: return "DS3231 clock";
    default:   return "unknown";
  }
}

bool appCommand(char *c) {
  if (strcmp(c, "st") == 0) {
    if (good) {
      Serial.print(F("TT_900 "));      Serial.print(tempF, 1);
      Serial.print(F(" F  MT_900 "));  Serial.print(humidity, 0);
      Serial.print(F(" %  TDP_900 ")); Serial.print(dewF, 1);
      Serial.print(F(" F  margin "));  Serial.print(tempF - dewF, 1);
      Serial.println(alarm ? F(" F  CONDENSATION RISK") : F(" F"));
    } else {
      Serial.println(F("SHT31 NOT READING: values are old"));
    }
    if (clockSeen) { Serial.print(F("clock chip reads ")); Serial.print(clockF, 1); Serial.println(F(" F")); }
    Serial.print(F("reads "));         Serial.print(reads);
    Serial.print(F("  no answer "));   Serial.print(noAnswer);
    Serial.print(F("  bad crc "));     Serial.print(badCrc);
    Serial.print(F("  freed "));       Serial.println(recoveries);
    return true;
  }
  if (strcmp(c, "scan") == 0) {
    if (busStuck()) { Serial.println(F("BUS STUCK: SDA is held low")); return true; }
    uint8_t found = 0;
    for (uint8_t a = 0x08; a < 0x78; a++) {
      Wire.beginTransmission(a);
      if (Wire.endTransmission() != 0) continue;
      Serial.print(F("0x"));  Serial.print(a, HEX);
      Serial.print(F("  "));  Serial.println(nameOf(a));
      found++;
    }
    Serial.print(found);
    Serial.println(F(" devices"));
    return true;
  }
  if (strcmp(c, "free") == 0) { busFree(); Serial.println(busStuck() ? F("STILL STUCK") : F("bus free")); return true; }
  return false;
}

void setup() {
  benchAppCommand = appCommand;
  benchBegin();
  Wire.begin();
}

void loop() {
  runTasks(tasks, 1);
  pollConsole();
  endScan();
}
