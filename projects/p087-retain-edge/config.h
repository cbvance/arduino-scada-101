#define SITE_NAME   "Pecan Flat GW-1"
#define FW_NAME     "p087-retain-edge"
#define FW_VERSION  "1.0.0"
// RS-485 port: Serial1. Module RO -> D0, DI -> D1, DE and RE -> D2.
#define RS485_DE    2
#define MB_BAUD     9600
#define MB_MAX_REGS 125
// The PC that runs the broker. A name or an address, in quotes.
#define MQTT_HOST   "192.168.1.20"
// Sparkplug B names: spBv1.0/<group>/<type>/<node>/<device>
#define SPB_GROUP   "PecanFlat"
#define SPB_NODE    "GW1"
#define SPB_SEND_DATA 1     // 1: send DATA and obey commands
#define SPB_STORE     1     // 1: keep data while the broker is away
// The time server. On a plant network, one on site.
#define NTP_SERVER  "pool.ntp.org"
#define NTP_EVERY_S 3600
// Where the kept record lives in the R4's data flash, and its version.
#define RETAIN_BASE    0
#define RETAIN_VERSION 1
