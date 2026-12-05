#pragma once
// LED indikator lokal (active-LOW): merah = ada isi, hijau = siap dipakai.
// LED kuning ikut relay pendingin secara hardware, tidak dikendalikan di sini.
#include <Arduino.h>

#include "config/AppConfig.h"

class Indicators {
 public:
  // Matikan semua LED saat start (HIGH dulu supaya pin boot D3/D4 tetap aman).
  void begin() {
    for (uint8_t pin : {AppConfig::PIN_LED_RED, AppConfig::PIN_LED_GREEN}) {
      digitalWrite(pin, HIGH);
      pinMode(pin, OUTPUT);
    }
  }

  // Perbarui kedua LED sekaligus.
  void show(bool hasObject, bool ready) {
    digitalWrite(AppConfig::PIN_LED_RED, hasObject ? LOW : HIGH);
    digitalWrite(AppConfig::PIN_LED_GREEN, ready ? LOW : HIGH);
  }
};
