// p004-scan: a task scheduler on millis() and a scan time monitor.
// 101 Arduino SCADA Projects, Project 4. Board: Uno R3.
// Self-contained so it reads the same as the book. From Project 5 on,
// the scheduler and the console come from bench.h.

const uint8_t PIN_HEARTBEAT = LED_BUILTIN;

struct Task {
  uint32_t period;        // milliseconds between runs
  uint32_t last;          // when it last ran
  void (*run)();          // the job
};

void readInputs();
void heartbeat();
void report();

Task tasks[] = {
  {   10, 0, readInputs },
  {  125, 0, heartbeat  },
  { 1000, 0, report     },
};

uint32_t scanCount = 0;
uint32_t scanMaxUs = 0;
uint8_t  inputImage = 0;    // D2-D7 packed into bits 0-5

// ---- console (from Project 3, trimmed) ----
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
    Serial.print(F("image 0b"));
    Serial.println(inputImage, BIN);
  } else if (strcmp(cmd, "ver") == 0) {
    Serial.println(F("p004-scan v1.0.0"));
  } else {
    Serial.println(F("commands: ai  di  ver"));
  }
}

void pollConsole() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      line[len] = '\0';
      runCommand(line);
      len = 0;
    } else if (len < sizeof(line) - 1) {
      line[len++] = c;
    }
  }
}

// ---- tasks ----
void readInputs() {
  uint8_t image = 0;
  for (uint8_t pin = 2; pin <= 7; pin++) {
    if (digitalRead(pin)) image |= 1 << (pin - 2);
  }
  inputImage = image;
}

void heartbeat() {
  static bool on = false;
  on = !on;
  digitalWrite(PIN_HEARTBEAT, on);
}

void report() {
  Serial.print(F("scans/s "));   Serial.print(scanCount);
  Serial.print(F("  max us "));  Serial.println(scanMaxUs);
  scanCount = 0;
  scanMaxUs = 0;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_HEARTBEAT, OUTPUT);
  for (uint8_t pin = 2; pin <= 7; pin++) pinMode(pin, INPUT_PULLUP);
  Serial.println(F("p004-scan v1.0.0"));
}

void loop() {
  uint32_t t0  = micros();
  uint32_t now = millis();
  for (Task &t : tasks) {
    if (now - t.last >= t.period) {      // survives millis() rollover
      t.last += t.period;                // holds the average rate
      t.run();
    }
  }
  pollConsole();
  scanCount++;
  uint32_t dt = micros() - t0;
  if (dt > scanMaxUs) scanMaxUs = dt;
}
