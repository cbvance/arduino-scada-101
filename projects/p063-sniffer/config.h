#define SITE_NAME   "Bench sniffer"
#define FW_NAME     "p063-sniffer"
#define FW_VERSION  "1.0.0"
// Listen only. Module RO -> 1 k -> GPIO16, with 2 k from GPIO16 to
// 0 V (the divider of Project 6). DE and RE both to 0 V. DI unused.
#define SNIFF_RX    16
#define SNIFF_TX    17
#define MB_BAUD     9600
#define MB_MAX_REGS 125
