// p038-stepper: a stepper motor with a speed ramp and a home switch.
// 101 Arduino SCADA Projects, Project 38. Board: Uno R3.
// Wiring: A4988 VDD 5 V, GND, VMOT to the output power terminal with
//   100 uF to GND. STEP D8, DIR D9, ENABLE D10 (low = enabled).
//   RESET joined to SLEEP. Home switch from TB1-4 (D5) to TB1-7.
// Never connect or disconnect the motor with the driver powered.
// Console: "go <steps>" moves that many steps from the present target.
//   "home" runs backward to the home switch and zeroes the count.
//   "pos", "en <0|1>", "spd <steps/s>", "acc <steps/s/s>".
#include "config.h"
#include "bench.h"

const uint8_t PIN_STEP = 8;
const uint8_t PIN_DIR  = 9;
const uint8_t PIN_EN   = 10;
const uint8_t PIN_HOME = 5;
const float   VMIN     = 50.0;         // steps/s: slowest running speed

long     position = 0;                 // the count. Not a measurement.
long     target   = 0;
float    speed    = 0;                 // steps per second, now
float    vmax     = 400.0;
float    accel    = 800.0;             // steps per second per second
uint32_t stepInterval = 0;             // microseconds between steps
uint32_t lastStep     = 0;
bool     homing   = false;

void planSpeed() {                     // 1 ms task
  long  togo  = labs(target - position);
  float brake = speed * speed / (2.0 * accel);   // steps needed to stop
  if (togo == 0)          speed = 0;
  else if (togo <= brake) speed -= accel * 0.001;
  else if (speed < vmax)  speed += accel * 0.001;
  if (togo > 0 && speed < VMIN) speed = VMIN;
  stepInterval = (speed > 0) ? (uint32_t)(1000000.0 / speed) : 0;
}

void checkHome() {                     // 10 ms task
  if (homing && digitalRead(PIN_HOME) == LOW) {
    homing   = false;
    position = 0;                      // this is where zero is
    target   = 0;
    speed    = 0;
    Serial.println(F("home found"));
  }
}

// Called every scan. Makes one step when it is due.
void stepper() {
  if (stepInterval == 0 || position == target) return;
  uint32_t now = micros();
  if (now - lastStep < stepInterval) return;
  lastStep = now;
  bool forward = target > position;
  digitalWrite(PIN_DIR, forward ? HIGH : LOW);
  digitalWrite(PIN_STEP, HIGH);
  delayMicroseconds(2);
  digitalWrite(PIN_STEP, LOW);
  position += forward ? 1 : -1;
}

Task tasks[] = {
  {  1, 0, planSpeed },
  { 10, 0, checkHome },
};
const uint8_t TASK_N = sizeof(tasks) / sizeof(tasks[0]);

bool appCommand(char *cmd) {
  if (strncmp(cmd, "go ", 3) == 0) {
    homing = false;
    target += atol(cmd + 3);
    return true;
  }
  if (strcmp(cmd, "home") == 0) {
    homing = true;
    target = position - 100000L;       // far enough to reach the switch
    return true;
  }
  if (strcmp(cmd, "pos") == 0) {
    Serial.print(F("pos "));  Serial.println(position);
    return true;
  }
  if (strncmp(cmd, "en ", 3) == 0) {
    digitalWrite(PIN_EN, cmd[3] == '1' ? LOW : HIGH);
    return true;
  }
  if (strncmp(cmd, "spd ", 4) == 0) {
    float v = atof(cmd + 4);
    if (v >= VMIN && v <= 2000.0) vmax = v;
    Serial.print(F("steps/s "));  Serial.println(vmax, 0);
    return true;
  }
  if (strncmp(cmd, "acc ", 4) == 0) {
    float v = atof(cmd + 4);
    if (v >= 50.0 && v <= 20000.0) accel = v;
    Serial.print(F("steps/s/s "));  Serial.println(accel, 0);
    return true;
  }
  return false;
}

void setup() {
  digitalWrite(PIN_EN, HIGH);          // disabled until "en 1"
  pinMode(PIN_EN, OUTPUT);
  pinMode(PIN_STEP, OUTPUT);
  pinMode(PIN_DIR, OUTPUT);
  pinMode(PIN_HOME, INPUT_PULLUP);
  benchAppCommand = appCommand;
  benchBegin();
}

void loop() {
  runTasks(tasks, TASK_N);
  stepper();
  pollConsole();
  endScan();
}
