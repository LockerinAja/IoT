#include <ESP8266WiFi.h>
#include "WifiManager.h"
#if __has_include("DeviceConfig.h")
#include "DeviceConfig.h"
#else
#include "DeviceConfig.example.h"
#endif
void connectWiFi() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  if (WIFI_SSID[0]) WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}
void maintainWiFi() {
  static unsigned long last = 0;
  if (WiFi.status() != WL_CONNECTED && millis() - last >= 30000) {
    last = millis();
    if (WIFI_SSID[0]) WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
}
