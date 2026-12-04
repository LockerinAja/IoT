#include <ESP8266WiFi.h>
#include "WifiManager.h"
#if __has_include("DeviceConfig.h")
#include "DeviceConfig.h"
#else
#include "DeviceConfig.example.h"
#endif

namespace {
WiFiEventHandler disconnectedHandler;
WiFiEventHandler gotIpHandler;
bool scanning=false;
uint32_t lastAttempt=0;

void scanForHotspot() {
  lastAttempt=millis();
  if(!WIFI_SSID[0]) {Serial.println(F("[WIFI] SSID is empty in DeviceConfig.h")); return;}
  WiFi.disconnect(false); // WiFi.persistent(false): no credential write to flash.
  WiFi.scanDelete();
  Serial.println(F("[WIFI] scanning 2.4 GHz networks..."));
  int result=WiFi.scanNetworks(true,true);
  scanning=result==WIFI_SCAN_RUNNING;
  if(!scanning) Serial.printf_P(PSTR("[WIFI] could not start scan: %d\n"),result);
}
}

bool wifiRadioBusy() {
  // Bound the join quiet window; offline controls resume even without a hotspot.
  return scanning || (WiFi.status()!=WL_CONNECTED && millis()-lastAttempt<10000);
}

void connectWiFi() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  // One retry owner: avoid SDK reconnect racing a diagnostic scan.
  WiFi.setAutoReconnect(false);
  disconnectedHandler=WiFi.onStationModeDisconnected([](const WiFiEventStationModeDisconnected& e) {
    Serial.printf_P(PSTR("[WIFI] disconnected reason=%u (8 can be our scheduled retry)\n"),unsigned(e.reason));
  });
  gotIpHandler=WiFi.onStationModeGotIP([](const WiFiEventStationModeGotIP& e) {
    Serial.println(String("[WIFI] connected; IP=")+e.ip.toString());
  });
  Serial.printf_P(PSTR("[WIFI] configured hotspot: [%s], name length=%u\n"),WIFI_SSID,unsigned(strlen(WIFI_SSID)));
  scanForHotspot();
}

void maintainWiFi() {
  if(scanning) {
    int count=WiFi.scanComplete();
    if(count==WIFI_SCAN_RUNNING) return;
    scanning=false;
    bool found=false;
    int bestSignal=-1000;
    int32_t targetChannel=0;
    uint8_t targetBssid[6]={};
    if(count>=0) for(int i=0;i<count;++i) {
      String name=WiFi.SSID(i);
      Serial.printf_P(PSTR("[SCAN] name=[%s] length=%u channel=%d signal=%d dBm\n"),
        name.c_str(),unsigned(name.length()),int(WiFi.channel(i)),int(WiFi.RSSI(i)));
      if(WiFi.SSID(i)!=WIFI_SSID) continue;
      found=true;
      if(WiFi.RSSI(i)>bestSignal) {
        bestSignal=WiFi.RSSI(i); targetChannel=WiFi.channel(i);
        memcpy(targetBssid,WiFi.BSSID(i),sizeof(targetBssid));
      }
      Serial.printf_P(PSTR("[WIFI] target FOUND channel=%d signal=%d dBm encryption=%u\n"),
        int(WiFi.channel(i)),int(WiFi.RSSI(i)),unsigned(WiFi.encryptionType(i)));
    }
    if(!found) Serial.printf_P(PSTR("[WIFI] target NOT FOUND; scan result=%d. Check hotspot name, band, visibility and distance.\n"),count);
    WiFi.scanDelete();
    // Still try joining: hidden SSIDs may not be named in scan results.
    Serial.println(F("[WIFI] attempting hotspot login..."));
    if(found) WiFi.begin(WIFI_SSID,WIFI_PASSWORD,targetChannel,targetBssid);
    else WiFi.begin(WIFI_SSID,WIFI_PASSWORD);
    lastAttempt=millis();
    return;
  }
  if(WiFi.status()!=WL_CONNECTED && millis()-lastAttempt>=30000) scanForHotspot();
}
