// p055-rs485-ping: the near end of the first RS-485 link. Once a
// second it sends a line and times the answer.
// 101 Arduino SCADA Projects, Project 55. Board: Uno R4 WiFi.
// Wiring: transceiver RO -> D0, DI -> D1, DE and RE -> D2 with a
//   10 k resistor from D2 to 0 V. A and B to the cable. The bias
//   resistors (560 ohm, A to 5 V and B to 0 V) are at this end.
// The other end runs p055-rs485-echo.
// Console: "st"; "de 0" release the line on time (normal), "de 1"
//   release it too early, "de 2" hold it 50 ms too long.
// Copy bench.h from lib/Bench into this folder.
#include "config.h"
#include "bench.h"

const uint32_t CHAR_US = 10 * 1000000UL / MB_BAUD;   // 8N1: 10 bits
uint8_t  deMode = 0;
bool     sending = false, waiting = false;
uint32_t sendUs = 0, holdUs = 0, sentMs = 0, lastMs = 0;
uint16_t sent = 0, answered = 0, lost = 0, seq = 0;
char     line[40];
uint8_t  len = 0;

void sendPing() {
  char msg[16];
  snprintf(msg, sizeof(msg), "PING %u\n", seq++);
  uint8_t n = strlen(msg);
  digitalWrite(RS485_DE, HIGH);                // take the line
  sendUs = micros();
  Serial1.print(msg);                          // returns before it is sent
  holdUs = n * CHAR_US + CHAR_US / 2;          // when the last bit is out
  if (deMode == 1) holdUs = n * CHAR_US / 2;   // too early: half is cut off
  if (deMode == 2) holdUs += 50000;            // too late: the answer is lost
  sending = true;
  waiting = true;
  sentMs  = millis();
  sent++;
  len = 0;
}

void link() {
  if (sending && micros() - sendUs >= holdUs) {
    digitalWrite(RS485_DE, LOW);               // give the line back
    sending = false;
  }
  while (Serial1.available()) {
    char c = Serial1.read();
    if (c == '\n' && waiting) {
      line[len] = '\0';
      waiting = false;
      answered++;
      Serial.print(line);
      Serial.print(F("  in "));
      Serial.print(millis() - sentMs);
      Serial.println(F(" ms"));
    } else if (c >= ' ' && len < sizeof(line) - 1) {
      line[len++] = c;
    }
  }
  if (waiting && millis() - sentMs >= 200) {
    waiting = false;
    lost++;
    Serial.println(F("NO ANSWER"));
  }
  if (!waiting && !sending && millis() - lastMs >= 1000) {
    lastMs = millis();
    sendPing();
  }
}

bool appCommand(char *cmd) {
  if (strcmp(cmd, "st") == 0) {
    Serial.print(F("sent "));        Serial.print(sent);
    Serial.print(F("  answered "));  Serial.print(answered);
    Serial.print(F("  lost "));      Serial.println(lost);
    return true;
  }
  if (strncmp(cmd, "de ", 3) == 0) {
    deMode = atoi(cmd + 3);
    sent = answered = lost = 0;
    return true;
  }
  return false;
}

void setup() {
  digitalWrite(RS485_DE, LOW);
  pinMode(RS485_DE, OUTPUT);
  Serial1.begin(MB_BAUD);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  link();
  pollConsole();
}
