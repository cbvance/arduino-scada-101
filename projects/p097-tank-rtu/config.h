#define SITE_NAME   "Pecan Flat RTU-2"
#define FW_NAME     "p097-tank-rtu"
#define FW_VERSION  "1.0.0"
// RS-485 port, as at the station: module RO -> A2, DI -> D13, DE and
// RE together -> D11. The address on the cable is 3.
#define RS485_RX    A2
#define RS485_TX    13
#define RS485_DE    11
#define MB_BAUD     9600
#define MB_ID       3
// The kept limits: two copies of a short record. This board has
// nothing else in its EEPROM.
#define RETAIN_BASE    0
#define RETAIN_VERSION 1
#define RETAIN_SETTLE_MS 3000
