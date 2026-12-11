#define SITE_NAME   "Pecan Flat GW-1"
#define FW_NAME     "p100-callout"
#define FW_VERSION  "2.1.0"
// RS-485 port: Serial1. Module RO -> D0, DI -> D1, DE and RE -> D2.
#define RS485_DE    2
#define MB_BAUD     9600
#define MB_MAX_REGS 125
// As Project 98.
#define MASTER_WATCH_S 10
#define IL1_ON_SILENCE 0
#define SCADA_WATCH_S  30
// The secure broker of Project 95.
#define MQTT_HOST   "192.168.1.20"
#define MQTT_PORT   8883
// An alarm of this priority or more urgent, left unacknowledged for
// this many seconds, calls a person. The call is repeated, and the
// dialer is missed, after the times below.
#define CALL_PRIORITY  2
#define CALL_DELAY_S   60
#define CALL_REPEAT_S  30
#define DIALER_WATCH_S 35
// #define NET_ETHERNET
