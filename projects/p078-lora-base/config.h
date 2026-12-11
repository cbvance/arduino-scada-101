#define SITE_NAME   "Pecan Flat GW-1"
#define FW_NAME     "p078-lora-base"
#define FW_VERSION  "1.0.0"
// Radio module: CS -> D10, RST -> D9, MOSI -> D11, MISO -> D12,
// SCK -> D13. The antenna is connected before power is applied.
#define LORA_CS     10
#define LORA_RST    9
// The frequency for your region, in Hz. 915 MHz is for the Americas.
// Use the band your module was built for and your country allows.
#define LORA_HZ     915000000UL
#define LORA_DBM    10
