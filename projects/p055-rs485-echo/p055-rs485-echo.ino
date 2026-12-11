// p055-rs485-echo: the far end of the first RS-485 link. It listens
// for a line of text and sends it back with ACK in front.
// 101 Arduino SCADA Projects, Project 55. Board: Uno R3 or Nano.
// Wiring: transceiver RO -> A2, DI -> D13, DE and RE -> D11 with a
//   10 k resistor from D11 to 0 V. A and B to TB1-17 and TB1-18.
// The other end runs p055-rs485-ping.
// Console: "st".
// Copy bench.h from lib/Bench into this folder.
#include <SoftwareSerial.h>
#include "config.h"
#include "bench.h"

SoftwareSerial rs485(RS485_RX, RS485_TX);
char     line[40];
uint8_t  len = 0;
bool     pending = false;
uint32_t gotMs = 0;
uint16_t heard = 0, answered = 0;

void link() {
  while (rs485.available()) {
    char c = rs485.read();
    if (c == '\n') {
      line[len] = '\0';
      len = 0;
      heard++;
      pending = true;
      gotMs = millis();
    } else if (c >= ' ' && len < sizeof(line) - 1) {
      line[len++] = c;
    }
  }
  // Wait 5 ms before answering, so the other end has stopped driving
  // the line and is listening.
  if (pending && millis() - gotMs >= 5) {
    pending = false;
    digitalWrite(RS485_DE, HIGH);              // take the line
    rs485.print(F("ACK "));
    rs485.println(line);                       // returns when it is sent
    digitalWrite(RS485_DE, LOW);               // give it back
    answered++;
  }
}

bool appCommand(char *cmd) {
  if (strcmp(cmd, "st") == 0) {
    Serial.print(F("heard "));      Serial.print(heard);
    Serial.print(F("  answered ")); Serial.println(answered);
    return true;
  }
  return false;
}

void setup() {
  digitalWrite(RS485_DE, LOW);                 // listen
  pinMode(RS485_DE, OUTPUT);
  rs485.begin(MB_BAUD);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  link();
  pollConsole();
}
