#define SITE_NAME   "Pecan Flat GW-1"
#define FW_NAME     "p094-access-levels"
#define FW_VERSION  "1.0.0"
// RS-485 port: Serial1. Module RO -> D0, DI -> D1, DE and RE -> D2.
#define RS485_DE    2
#define MB_BAUD     9600
#define MB_MAX_REGS 125
// The LCD backpack: SDA -> A4, SCL -> A5, VCC -> 5 V, GND -> 0 V.
#define LCD_ADDR    0x27
// The keypad, looking at its face, pins left to right: rows 1 to 4,
// then columns 1 to 4. D10 to D13 are left free for the SPI bus.
#define KEYPAD_ROWS { 3, 4, 5, 6 }
#define KEYPAD_COLS { 7, 8, 9, A0 }
#define ENTRY_TIMEOUT_MS 15000
#define NTP_SERVER  "pool.ntp.org"
#define HORN_PIN    A1
// The SD card module of Project 79: CS -> D10, MOSI -> D11,
// MISO -> D12, SCK -> D13. Without a card the journal is kept in
// memory only, and says so.
#define SD_CS       10
#define EVENT_FILE  "EVENTS.CSV"
// The PINs. Four to six digits. Change them, and do not put the real
// ones in a public repository.
#define PIN_OPERATOR   "1234"
#define PIN_SUPERVISOR "5678"
// A level ends after this long without a key.
#define ACCESS_IDLE_MS 120000
// Three wrong PINs lock PIN entry for this long.
#define ACCESS_LOCK_MS 60000
