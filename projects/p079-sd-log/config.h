#define SITE_NAME   "Pecan Flat GW-1"
#define FW_NAME     "p079-sd-log"
#define FW_VERSION  "1.0.0"
// RS-485 port: Serial1. Module RO -> D0, DI -> D1, DE and RE -> D2.
#define RS485_DE    2
#define MB_BAUD     9600
#define MB_MAX_REGS 125
// SD module: CS -> D10, MOSI -> D11, MISO -> D12, SCK -> D13.
#define SD_CS       10
#define LOG_EVERY_S 60
