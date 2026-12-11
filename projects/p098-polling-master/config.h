#define SITE_NAME   "Pecan Flat GW-1"
#define FW_NAME     "p098-polling-master"
#define FW_VERSION  "2.0.0"
// RS-485 port: Serial1. Module RO -> D0, DI -> D1, DE and RE -> D2.
#define RS485_DE    2
#define MB_BAUD     9600
#define MB_MAX_REGS 125
// The station is told to expect the master's heartbeat this often,
// in seconds. If it stops, the station drops IL-1 and says so.
#define MASTER_WATCH_S 10
// What IL-1 does when the tank cannot be heard. 0: the pumps go on
// running, with an alarm. 1: the pumps are inhibited. This is a
// decision for the owner of the site, made on paper, before the FAT.
#define IL1_ON_SILENCE 0
// The SCADA system is missed after this many seconds without a new
// heartbeat, once it has written one.
#define SCADA_WATCH_S  30
// For wired Ethernet in place of WiFi, remove the two slashes:
// #define NET_ETHERNET
