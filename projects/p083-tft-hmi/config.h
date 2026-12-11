#define SITE_NAME   "Pecan Flat HMI-1"
#define FW_NAME     "p083-tft-hmi"
#define FW_VERSION  "1.0.0"
// The PC that runs the broker. GW-1 runs p070-mqtt-commands.
#define MQTT_HOST   "192.168.1.20"
// The display, on the ESP32's usual SPI pins: SCK 18, MOSI 23,
// MISO 19. Module VCC and LED to 3V3, GND to GND.
#define TFT_CS      5
#define TFT_DC      2
#define TFT_RST     4
// The touch panel on the same SPI pins: T_CLK 18, T_DIN 23, T_DO 19.
#define TOUCH_CS    15
#define TOUCH_IRQ   27
// From the "cal" command. These are a starting point: every panel
// differs, and yours will be wrong until it has been calibrated.
#define TOUCH_SWAP  1
#define TOUCH_X0    3800
#define TOUCH_X1    300
#define TOUCH_Y0    3800
#define TOUCH_Y1    300
// The level bar: its scale in feet, and the step of the +/- keys.
#define BAR_LO      0.0
#define BAR_HI      12.0
#define SP_STEP     0.25
