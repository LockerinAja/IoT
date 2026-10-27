#include <ESP8266WiFi.h>
#include "WiFiManager.h"
#include "../secret/Secrets.h"

void connectWiFi() {
  Serial.println("Menghubungkan ke WiFi...");

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi berhasil terhubung!");

  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}
