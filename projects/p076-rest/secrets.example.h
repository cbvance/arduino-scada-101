// secrets.example.h - copy this file to secrets.h in the same folder
// and put your own network in it. secrets.h is listed in .gitignore:
// a password does not belong in a repository.
#define WIFI_SSID "your-network-name"
#define WIFI_PASS "your-network-password"
// Wired Ethernet only: a made-up address, unique on your network.
#define NET_MAC   { 0xDE, 0xAD, 0xBE, 0xEF, 0x10, 0x01 }
// Project 94: the name and password the web page asks for before a
// setpoint may be changed, as "name:password" in base64. This one is
// operator:pecan. Make your own:  printf 'name:password' | base64
#define WEB_AUTH_B64 "b3BlcmF0b3I6cGVjYW4="
// Project 95: the name and password GW-1 gives the broker.
#define MQTT_USER "gw1"
#define MQTT_PASS "change-this-one"
