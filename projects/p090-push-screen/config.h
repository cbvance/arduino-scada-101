#define SITE_NAME   "Pecan Flat GW-1"
#define FW_NAME     "p090-push-screen"
#define FW_VERSION  "1.0.0"
// RS-485 port: Serial1. Module RO -> D0, DI -> D1, DE and RE -> D2.
#define RS485_DE    2
#define MB_BAUD     9600
#define MB_MAX_REGS 125
// The time server. On a plant network, one on site.
#define NTP_SERVER  "pool.ntp.org"
// How many browsers may listen at once. Each costs a connection.
#define STREAM_N    2
// With nothing to report, say "still here" this often.
#define STREAM_BEAT_MS 5000
