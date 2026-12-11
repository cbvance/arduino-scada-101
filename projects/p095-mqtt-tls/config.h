#define SITE_NAME   "Pecan Flat GW-1"
#define FW_NAME     "p095-mqtt-tls"
#define FW_VERSION  "1.0.0"
// RS-485 port: Serial1. Module RO -> D0, DI -> D1, DE and RE -> D2.
#define RS485_DE    2
#define MB_BAUD     9600
#define MB_MAX_REGS 125
// The PC that runs the broker. A name or an address, in quotes.
#define MQTT_HOST   "192.168.1.20"
// The broker now listens inside TLS, on 8883. MQTT_HOST above must
// be written exactly as it was given to make-certs.sh.
#define MQTT_PORT   8883
