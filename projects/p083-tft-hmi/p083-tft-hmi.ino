// p083-tft-hmi: an operator panel that is its own device. An ESP32
// with a 2.8 in touch screen joins the network, listens to the
// broker of Part VII, draws the station, and can ask for the lead
// start level to be changed. It is wired to nothing but its supply.
// 101 Arduino SCADA Projects, Project 83. Board: ESP32.
// The bench: GW-1 runs p070-mqtt-commands; Mosquitto runs on the PC.
// Wiring: see config.h. The module is a 3.3 V part: do not use it
//   on a 5 V board.
// Console: "st"; "cal" calibrates the touch panel; "touch" prints
//   each touch.
// Copy bench.h, net.h, secrets.h, mqtt.h, font5x7.h, ili9341.h, and
// xpt2046.h from lib/Bench.
#include "config.h"
#include "bench.h"
#include "net.h"
#include "mqtt.h"
#include "ili9341.h"
#include "xpt2046.h"

// Colour is for what is wrong. Everything normal is grey, white, or
// near black, so that the one thing that is red is seen.
const uint16_t C_BACK = RGB565(200, 200, 200), C_INK = RGB565(30, 30, 30);
const uint16_t C_PALE = RGB565(235, 235, 235), C_DARK = RGB565(110, 110, 110);
const uint16_t C_WHITE = 0xFFFF, C_RED = RGB565(220, 0, 0), C_BLACK = 0;

Mqtt mqtt;

// ---------------------------------------------------- what has been heard
bool   gwOnline = false, rtuOnline = false;
float  level = 0, flow = 0, spLead = 0, spLag = 0, spStop = 0;
int    p101 = 0, p102 = 0, alarms = 0;
bool   heard = false;                  // a level has arrived since connecting
char   resultText[40] = "";
uint32_t resultMs = 0;
uint16_t messages = 0;

void onConnect() {
  heard = false;                       // believe nothing from before
  gwOnline = rtuOnline = false;
  mqttPublish(mqtt, "pecanflat/HMI1/status", "online", 1, true);
  mqttSubscribe(mqtt, "pecanflat/#", 0);
}
void onMessage(char *topic, uint8_t *data, uint16_t len, bool retained) {
  char text[40];
  uint16_t n = len < sizeof(text) - 1 ? len : sizeof(text) - 1;
  memcpy(text, data, n);
  text[n] = '\0';
  messages++;
  if (strncmp(topic, "pecanflat/", 10) != 0) return;
  const char *t = topic + 10;
  if (strcmp(t, "GW1/status") == 0)             gwOnline  = strcmp(text, "online") == 0;
  else if (strcmp(t, "RTU1/status") == 0)       rtuOnline = strcmp(text, "online") == 0;
  else if (strcmp(t, "RTU1/LT_100") == 0)       { level = atof(text); heard = true; }
  else if (strcmp(t, "RTU1/FT_100") == 0)       flow   = atof(text);
  else if (strcmp(t, "RTU1/P101_State") == 0)   p101   = atoi(text);
  else if (strcmp(t, "RTU1/P102_State") == 0)   p102   = atoi(text);
  else if (strcmp(t, "RTU1/Alarms") == 0)       alarms = atoi(text);
  else if (strcmp(t, "RTU1/SP_LeadStart") == 0) spLead = atof(text);
  else if (strcmp(t, "RTU1/SP_LagStart") == 0)  spLag  = atof(text);
  else if (strcmp(t, "RTU1/SP_Stop") == 0)      spStop = atof(text);
  else if (strcmp(t, "RTU1/result") == 0 && !retained) {
    strncpy(resultText, text, sizeof(resultText) - 1);
    resultMs = millis();
  }
}

// The picture is only as good as the worst link in the chain to it.
// Each has its own words, because each sends a different person.
const char *trouble() {
  if (!netUp())             return "NO NETWORK";
  if (mqtt.state != MQ_UP)  return "NO BROKER";
  if (!gwOnline)            return "GW-1 OFFLINE";
  if (!rtuOnline)           return "RTU-1 NOT ANSWERING";
  if (!heard)               return "WAITING FOR DATA";
  return nullptr;
}

// --------------------------------------------------------------- buttons
struct Button { int16_t x, y, w, h; const char *label; };
enum { B_MINUS, B_PLUS, B_SET, B_CANCEL, BUTTON_N };
const Button button[BUTTON_N] = {
  { 196, 128, 52, 40, "-" }, { 256, 128, 52, 40, "+" },
  { 196, 176, 52, 30, "SET" }, { 256, 176, 52, 30, "ESC" },
};
int8_t pressed = -1;                   // the button the finger landed on
bool   editing = false;                // a new value has been proposed
float  proposed = 0;
uint32_t editMs = 0;

int8_t buttonAt(int16_t x, int16_t y) {
  for (uint8_t i = 0; i < BUTTON_N; i++) {
    const Button &b = button[i];
    if (x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h) return i;
  }
  return -1;
}
void drawButton(uint8_t i, bool down) {
  const Button &b = button[i];
  bool live = !(i >= B_SET && !editing);          // SET and ESC need a proposal
  uint16_t face = down ? C_DARK : C_PALE, ink = live ? (down ? C_WHITE : C_INK) : C_DARK;
  tftFill(b.x, b.y, b.w, b.h, face);
  tftFrame(b.x, b.y, b.w, b.h, live ? C_INK : C_DARK);
  int16_t tw = strlen(b.label) * 12;
  tftText(b.x + (b.w - tw) / 2, b.y + (b.h - 16) / 2, b.label, ink, face, 2);
}

void act(uint8_t i) {
  if (trouble()) return;               // no orders from a blind screen
  if (i == B_MINUS || i == B_PLUS) {
    if (!editing) proposed = spLead;
    proposed += (i == B_PLUS) ? SP_STEP : -SP_STEP;
    if (proposed < 0.5)  proposed = 0.5;
    if (proposed > 20.0) proposed = 20.0;
    editing = true;
  } else if (i == B_SET && editing) {
    char text[12];
    snprintf(text, sizeof(text), "%.2f", proposed);
    // Not retained, and no promise that it was done. The answer
    // comes back on the result topic, and the proof on SP_LeadStart.
    mqttPublish(mqtt, "pecanflat/RTU1/set/SP_LeadStart", text, 1, false);
    strcpy(resultText, "SENT...");
    resultMs = millis();
    editing = false;
  } else if (i == B_CANCEL) {
    editing = false;
  }
  editMs = millis();
}

// ---------------------------------------------------------------- drawing
// Each field remembers what it last drew and is redrawn only when
// that changes, so the screen never flickers and never falls behind.
char shown[8][24];
bool field(uint8_t slot, const char *text) {
  if (strcmp(shown[slot], text) == 0) return false;
  strncpy(shown[slot], text, sizeof(shown[slot]) - 1);
  return true;
}
const int16_t BAR_X = 16, BAR_Y = 40, BAR_W = 44, BAR_H = 150;
int16_t barShown = -1, marksShown = -1;
int16_t barRow(float ft) {
  float f = (ft - BAR_LO) / (BAR_HI - BAR_LO);
  f = f < 0 ? 0 : f > 1 ? 1 : f;
  return (int16_t)(f * BAR_H + 0.5);
}

void drawFrame() {
  tftFill(0, 0, TFT_W, TFT_H, C_BACK);
  tftFill(0, 0, TFT_W, 26, C_DARK);
  tftText(6, 5, "PECAN FLAT", C_WHITE, C_DARK, 2);
  tftFrame(BAR_X - 2, BAR_Y - 2, BAR_W + 4, BAR_H + 4, C_INK);
  tftText(BAR_X, BAR_Y + BAR_H + 8, "LT-100", C_INK, C_BACK, 1);
  tftText(84, 40, "LEVEL", C_INK, C_BACK, 1);
  tftText(84, 84, "FLOW", C_INK, C_BACK, 1);
  tftText(84, 128, "P-101", C_INK, C_BACK, 1);
  tftText(84, 168, "P-102", C_INK, C_BACK, 1);
  tftText(196, 40, "LEAD START", C_INK, C_BACK, 1);
  memset(shown, 0, sizeof(shown));
  barShown = marksShown = -1;
  for (uint8_t i = 0; i < BUTTON_N; i++) drawButton(i, false);
}

void drawPump(uint8_t slot, int16_t y, int state, bool old) {
  static const char *const NAME[] = { "STOP ", "START", "RUN  ", "STOPG", "FAULT" };
  const char *text = old ? "-----" : NAME[state < 0 || state > 4 ? 4 : state];
  if (!field(slot, text)) return;
  bool fault = !old && state == 4, run = !old && state == 2;
  uint16_t face = fault ? C_RED : run ? C_WHITE : C_BACK;
  tftFill(84, y, 96, 26, face);
  tftFrame(84, y, 96, 26, C_INK);
  tftText(102, y + 5, text, fault ? C_WHITE : C_INK, face, 2);
}

void draw() {
  char text[24];
  const char *why = trouble();
  bool old = why != nullptr;
  // The level as a bar. Only the part that changed is painted.
  int16_t rows = old ? 0 : barRow(level);
  int16_t marks = old ? -1 : barRow(spLead) * 200 + barRow(spStop);
  if (rows != barShown || marks != marksShown) {
    marksShown = marks;
    tftFill(BAR_X, BAR_Y, BAR_W, BAR_H - rows, C_PALE);
    tftFill(BAR_X, BAR_Y + BAR_H - rows, BAR_W, rows, C_DARK);
    // The start and stop levels, as marks across the bar.
    if (!old) {
      tftFill(BAR_X, BAR_Y + BAR_H - barRow(spLead), BAR_W, 2, C_BLACK);
      tftFill(BAR_X, BAR_Y + BAR_H - barRow(spStop), BAR_W, 2, C_BLACK);
    }
    barShown = rows;
  }
  if (old) strcpy(text, "----- ft");
  else     snprintf(text, sizeof(text), "%5.2f ft", level);
  if (field(0, text)) tftField(84, 52, text, 8, C_INK, C_BACK, 2);
  if (old) strcpy(text, "----- gpm");
  else     snprintf(text, sizeof(text), "%5.1f gpm", flow);
  if (field(1, text)) tftField(84, 96, text, 9, C_INK, C_BACK, 2);
  drawPump(2, 138, p101, old);
  drawPump(3, 178, p102, old);
  if (old) strcpy(text, "----- ft");
  else     snprintf(text, sizeof(text), "%5.2f ft", spLead);
  if (field(4, text)) tftField(196, 52, text, 8, C_INK, C_BACK, 2);
  // A proposed value is shown apart from the real one, and marked.
  if (editing) snprintf(text, sizeof(text), "NEW %5.2f", proposed);
  else         strcpy(text, "");
  if (field(5, text)) {
    tftField(196, 84, text, 9, C_INK, editing ? C_WHITE : C_BACK, 2);
    drawButton(B_SET, false);
    drawButton(B_CANCEL, false);
  }
  // Top right: the state of the picture itself.
  if (field(6, why ? why : "LIVE")) {
    tftFill(130, 0, 190, 26, why ? C_BLACK : C_DARK);
    tftField(134, 9, why ? why : "LIVE", 30, C_WHITE, why ? C_BLACK : C_DARK, 1);
  }
  // Bottom line: an alarm outranks the answer to the last command.
  bool alarm = !old && alarms != 0, recent = millis() - resultMs < 8000 && resultText[0];
  if (alarm)       snprintf(text, sizeof(text), "STATION ALARM %04X", (unsigned)alarms);
  else if (recent) snprintf(text, sizeof(text), "%.22s", resultText);
  else             strcpy(text, "");
  if (field(7, text)) {
    tftFill(0, 212, TFT_W, 28, alarm ? C_RED : C_BACK);
    tftField(6, 218, text, 22, alarm ? C_WHITE : C_INK, alarm ? C_RED : C_BACK, 2);
  }
}

// ------------------------------------------------------------ calibration
uint8_t  calStep = 0;                  // 0 off, 1 first target, 2 second
uint16_t calRaw[2][2];
bool     echoTouch = false;

void calTarget(int16_t x, int16_t y) {
  tftFill(0, 0, TFT_W, TFT_H, C_WHITE);
  tftFill(x - 12, y - 1, 25, 3, C_BLACK);
  tftFill(x - 1, y - 12, 3, 25, C_BLACK);
  tftText(70, 112, "TOUCH THE CROSS", C_INK, C_WHITE, 2);
}
void calTouch() {
  uint16_t a = TOUCH_SWAP ? touch.rawY : touch.rawX, b = TOUCH_SWAP ? touch.rawX : touch.rawY;
  calRaw[calStep - 1][0] = a;
  calRaw[calStep - 1][1] = b;
  if (calStep == 1) { calStep = 2; calTarget(300, 220); return; }
  // Two points, 280 dots apart across and 200 down, give the raw
  // reading at each edge by a straight line.
  float perX = (calRaw[1][0] - (float)calRaw[0][0]) / 280.0;
  float perY = (calRaw[1][1] - (float)calRaw[0][1]) / 200.0;
  Serial.println(F("Put these in config.h:"));
  Serial.print(F("#define TOUCH_X0    ")); Serial.println((long)(calRaw[0][0] - 20 * perX));
  Serial.print(F("#define TOUCH_X1    ")); Serial.println((long)(calRaw[0][0] + 299 * perX));
  Serial.print(F("#define TOUCH_Y0    ")); Serial.println((long)(calRaw[0][1] - 20 * perY));
  Serial.print(F("#define TOUCH_Y1    ")); Serial.println((long)(calRaw[0][1] + 219 * perY));
  calStep = 0;
  drawFrame();
}

void touches() {
  touchPoll(TFT_W, TFT_H);
  if (calStep) {
    if (touch.released) calTouch();
    return;
  }
  if (touch.down && pressed == -1 && !touch.released) {
    int8_t b = buttonAt(touch.x, touch.y);
    if (b >= 0 && pressed != b) { pressed = b; drawButton(b, true); }
    else if (b < 0) pressed = -2;      // landed on nothing: ignore this touch
  }
  if (touch.released) {
    if (echoTouch) {
      Serial.print(F("touch ")); Serial.print(touch.upX); Serial.print(' '); Serial.print(touch.upY);
      Serial.print(F("  raw ")); Serial.print(touch.rawX); Serial.print(' '); Serial.println(touch.rawY);
    }
    // A button acts when the finger lifts, and only if it lifts
    // from the button it landed on. Sliding off is the way out.
    if (pressed >= 0) {
      bool same = buttonAt(touch.upX, touch.upY) == pressed;
      uint8_t b = pressed;
      pressed = -1;
      if (same) act(b);
      drawButton(b, false);
      memset(shown[5], 0xFF, 1);       // the SET and ESC faces may have changed
    }
    pressed = -1;
  }
  // A proposal nobody finished is withdrawn.
  if (editing && millis() - editMs > 15000) editing = false;
}

bool appCommand(char *c) {
  if (strcmp(c, "st") == 0) {
    mqttPrint(mqtt);
    Serial.print(F("messages "));  Serial.print(messages);
    Serial.print(F("  touches ")); Serial.print(touch.touches);
    Serial.print(F("  state: "));  Serial.println(trouble() ? trouble() : "LIVE");
    return true;
  }
  if (strcmp(c, "cal") == 0)   { calStep = 1; calTarget(20, 20); return true; }
  if (strcmp(c, "touch") == 0) { echoTouch = !echoTouch; return true; }
  return false;
}

void setup() {
  benchAppCommand = appCommand;
  benchBegin();
  tftBegin();
  touchBegin();
  drawFrame();
  draw();                              // it says NO NETWORK before it has one
  netBegin();
  mqtt.host       = MQTT_HOST;
  mqtt.port       = 1883;
  mqtt.clientId   = "pecanflat-hmi1";
  mqtt.keepAlive  = 30;
  mqtt.willTopic  = "pecanflat/HMI1/status";
  mqtt.willData   = (const uint8_t *)"offline";
  mqtt.willLen    = 7;
  mqtt.willQos    = 1;
  mqtt.willRetain = true;
  mqtt.onConnect  = onConnect;
  mqtt.onMessage  = onMessage;
}

void loop() {
  mqttLoop(mqtt);
  touches();
  if (!calStep) draw();
  pollConsole();
}
