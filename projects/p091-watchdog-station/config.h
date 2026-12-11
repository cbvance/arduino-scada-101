#define SITE_NAME   "Pecan Flat RTU-1"
#define FW_NAME     "p091-watchdog-station"
#define FW_VERSION  "1.0.0"
// RS-485 port, on SoftwareSerial because the one hardware port is
// the console. Module RO -> A2, DI -> D13, DE and RE together -> D11.
#define RS485_RX    A2
#define RS485_TX    13
#define RS485_DE    11
#define MB_BAUD     9600
#define MB_ID       1
// Where the kept setpoints live in the EEPROM: two copies of 24
// bytes. Addresses 0 to 63 are left to the sketches of Parts III and V.
#define RETAIN_BASE    64
// Change this number whenever the record changes shape. An old
// record is then ignored instead of misread.
#define RETAIN_VERSION 1
// A changed setpoint is saved once it has stood this long.
#define RETAIN_SETTLE_MS 3000
