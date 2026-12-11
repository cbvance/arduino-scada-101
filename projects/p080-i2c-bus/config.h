#define SITE_NAME   "Pecan Flat GW-1"
#define FW_NAME     "p080-i2c-bus"
#define FW_VERSION  "1.0.0"
// I2C on the Uno R4 WiFi: SDA -> A4, SCL -> A5.
#define SHT_ADDR    0x44     // 0x45 if the address pin is pulled high
// Alarm when the air in the panel is this close to its dew point.
#define DEW_MARGIN_F 5.0
