// p003-console: a command line on the USB serial port.
// 101 Arduino SCADA Projects, Project 3. Board: Uno R3.
// Serial monitor: 115200 baud, line ending Newline.
// Pin roles: D0-D1 serial, D2-D7 inputs, D8-D13 outputs.

char    line[32];
uint8_t len = 0;

void runCommand(char *cmd) {
  if (strcmp(cmd, "ai") == 0) {
    for (uint8_t ch = 0; ch < 4; ch++) {
      Serial.print('A');  Serial.print(ch);
      Serial.print('=');  Serial.print(analogRead(A0 + ch));
      Serial.print(F("  "));
    }
    Serial.println();
  } else if (strcmp(cmd, "di") == 0) {
    for (uint8_t pin = 2; pin <= 7; pin++) {
      Serial.print('D');  Serial.print(pin);
      Serial.print('=');  Serial.print(digitalRead(pin));
      Serial.print(F("  "));
    }
    Serial.println();
  } else if (strncmp(cmd, "do ", 3) == 0) {
    int pin = 0, val = 0;
    bool ok = sscanf(cmd + 3, "%d %d", &pin, &val) == 2;
    if (ok && pin >= 8 && pin <= 13) {
      pinMode(pin, OUTPUT);
      digitalWrite(pin, val ? HIGH : LOW);
    } else {
      Serial.println(F("usage: do <8-13> <0|1>"));
    }
  } else if (strcmp(cmd, "ver") == 0) {
    Serial.println(F("p003-console v1.0.0"));
  } else {
    Serial.println(F("commands: ai  di  do <pin> <0|1>  ver"));
  }
}

void pollConsole() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;            // ignore carriage return
    if (c == '\n') {                    // end of line: act on it
      line[len] = '\0';
      runCommand(line);
      len = 0;
      Serial.print(F("> "));
    } else if (len < sizeof(line) - 1) {
      line[len++] = c;                  // room left: keep it
    }                                   // no room: drop it
  }
}

void setup() {
  Serial.begin(115200);
  for (uint8_t pin = 2; pin <= 7; pin++) pinMode(pin, INPUT);
  Serial.println(F("p003-console v1.0.0"));
  Serial.print(F("> "));
}

void loop() {
  pollConsole();
}
