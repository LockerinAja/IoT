#pragma once
// Koneksi Wi-Fi station. Reconnect ditangani SDK ESP8266 secara otomatis,
// modul ini hanya memulai koneksi dan mencatat perubahan status ke Serial.

namespace WifiManager {

// Mulai koneksi ke hotspot dari DeviceConfig.h.
void begin();

// true bila sudah tersambung dan punya IP.
bool connected();

}  // namespace WifiManager
