#define SITE_NAME   "Pecan Flat GW-1"
#define FW_NAME     "p082-oled-trend"
#define FW_VERSION  "1.0.0"
// RS-485 port: Serial1. Module RO -> D0, DI -> D1, DE and RE -> D2.
#define RS485_DE    2
#define MB_BAUD     9600
#define MB_MAX_REGS 125
// The OLED: SDA -> A4, SCL -> A5, VCC -> 5 V or 3.3 V as the module
// is marked, GND -> 0 V. Address 0x3C on most.
#define OLED_ADDR   0x3C
// One sample this often. 96 samples across: 2 s gives 3.2 minutes,
// 15 s gives 24 minutes, 60 s gives 96 minutes.
#define TREND_PERIOD_MS 2000
// The scale of the trend, in feet. Fixed.
#define TREND_LO    0.0
#define TREND_HI    12.0
