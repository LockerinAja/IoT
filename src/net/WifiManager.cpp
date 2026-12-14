#include "WifiManager.h"

#include <ESP8266WiFi.h>

#include "config/Secrets.h"

namespace {
WiFiEventHandler onConnectedHandler;
WiFiEventHandler onDisconnectedHandler;
}  // namespace

namespace WifiManager {

void begin() {
  WiFi.persistent(false);              // jangan tulis kredensial ke flash setiap boot
  WiFi.mode(WIFI_STA);
  WiFi.setSleepMode(WIFI_NONE_SLEEP);  // koneksi lebih stabil, beban kecil untuk perangkat ber-PSU
  WiFi.setAutoReconnect(true);

  onConnectedHandler = WiFi.onStationModeGotIP([](const WiFiEventStationModeGotIP& event) {
    Serial.printf_P(PSTR("[WIFI] tersambung, IP=%s\n"), event.ip.toString().c_str());
  });
  onDisconnectedHandler = WiFi.onStationModeDisconnected([](const WiFiEventStationModeDisconnected& event) {
    Serial.printf_P(PSTR("[WIFI] terputus, reason=%u\n"), static_cast<unsigned>(event.reason));
  });

  if (!WIFI_SSID[0]) Serial.println(F("[WIFI] WIFI_SSID kosong di DeviceConfig.h"));
  Serial.printf_P(PSTR("[WIFI] menyambung ke [%s]...\n"), WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

bool connected() { return WiFi.status() == WL_CONNECTED; }

}  // namespace WifiManager
