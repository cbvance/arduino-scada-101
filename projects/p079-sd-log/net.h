// net.h - one name for the network classes, so the Modbus TCP code is
// the same on every board. 101 Arduino SCADA Projects, Part VI.
//   Uno R4 WiFi   WiFiS3, which comes with the board package
//   ESP32         WiFi, which comes with the board package
//   Wired         define NET_ETHERNET in config.h for a W5500 module
//                 or an Ethernet Shield 2 and the Arduino Ethernet
//                 library
// The network name and password are in secrets.h, which is not in
// the repository. Copy secrets.example.h to secrets.h and edit it.
#ifndef NET_H
#define NET_H
#include "secrets.h"

#if defined(NET_ETHERNET)
  #include <SPI.h>
  #include <Ethernet.h>
  typedef EthernetServer NetServer;
  typedef EthernetClient NetClient;
#elif defined(ARDUINO_ARCH_ESP32)
  #include <WiFi.h>
  typedef WiFiServer NetServer;
  typedef WiFiClient NetClient;
#else
  #include <WiFiS3.h>
  typedef WiFiServer NetServer;
  typedef WiFiClient NetClient;
#endif

// Joins the network. Waits up to 20 s, which is acceptable once, in
// setup(). Returns true with an address.
inline bool netBegin() {
#if defined(NET_ETHERNET)
  static uint8_t mac[] = NET_MAC;
  Ethernet.begin(mac);                         // address from DHCP
  IPAddress ip = Ethernet.localIP();
#else
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) delay(250);
  // The address can arrive a moment after the connection does.
  while (WiFi.localIP() == IPAddress(0, 0, 0, 0) && millis() - t0 < 20000) delay(250);
  IPAddress ip = WiFi.localIP();
#endif
  Serial.print(F("network "));
  if (ip == IPAddress(0, 0, 0, 0)) {
    Serial.println(F("NOT CONNECTED"));
    return false;
  }
  Serial.println(ip);
  return true;
}

inline bool netUp() {
#if defined(NET_ETHERNET)
  return Ethernet.linkStatus() != LinkOFF;
#else
  return WiFi.status() == WL_CONNECTED;
#endif
}

#endif
