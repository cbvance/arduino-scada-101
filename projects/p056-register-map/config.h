#define SITE_NAME   "Pecan Flat RTU-1"
#define FW_NAME     "p056-register-map"
#define FW_VERSION  "1.0.0"
// RS-485 port, on SoftwareSerial because the one hardware port is
// the console. Module RO -> A2, DI -> D13, DE and RE together -> D11.
#define RS485_RX    A2
#define RS485_TX    13
#define RS485_DE    11
#define MB_BAUD     9600
#define MB_ID       1
