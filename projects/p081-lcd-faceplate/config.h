#define SITE_NAME   "Pecan Flat GW-1"
#define FW_NAME     "p081-lcd-faceplate"
#define FW_VERSION  "1.0.0"
// RS-485 port: Serial1. Module RO -> D0, DI -> D1, DE and RE -> D2.
#define RS485_DE    2
#define MB_BAUD     9600
#define MB_MAX_REGS 125
// The LCD backpack: SDA -> A4, SCL -> A5, VCC -> 5 V, GND -> 0 V.
// 0x27 on most backpacks, 0x3F on some. "scan" on the console finds it.
#define LCD_ADDR    0x27
