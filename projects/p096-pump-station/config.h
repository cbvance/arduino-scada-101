#define SITE_NAME   "Pecan Flat RTU-1"
#define FW_NAME     "p096-pump-station"
#define FW_VERSION  "2.0.0"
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
// The second kept record: the station's own history and its totals.
// Two copies of 34 bytes, after the setpoints.
#define LIFE_BASE      128
#define LIFE_VERSION   1
// After any start, and after the supply returns, wait this long
// before a pump may be started.
#define RESTART_DELAY_MS 10000
// The supply watch. The bus is 24 V. Below 19 it is going.
#define PW_FAIL_V      19.0
#define PW_GOOD_V      21.0
#define PW_RETURN_MS   2000
// Register map version 2: the additions of Part X. See stationmap.h.
#define MAP_V2
