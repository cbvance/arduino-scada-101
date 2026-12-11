#define SITE_NAME   "Pecan Flat VFD-101"
#define FW_NAME     "p059-drive-sim"
#define FW_VERSION  "1.0.0"
// RS-485 port, on SoftwareSerial, pins as on the station:
// module RO -> A2, DI -> D13, DE and RE together -> D11.
#define RS485_RX    A2
#define RS485_TX    13
#define RS485_DE    11
#define MB_BAUD     9600
#define MB_ID       2
#define MB_MAX_REGS 16
