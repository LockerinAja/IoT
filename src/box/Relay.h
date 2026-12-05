#pragma once
// Satu kanal relay HW-316 (active-LOW).
// ON  = pin OUTPUT LOW (arus optocoupler mengalir ke pin).
// OFF = pin INPUT mengambang (atau OUTPUT HIGH bila RELAY_OFF_FLOATING = false).
#include <Arduino.h>

class Relay {
 public:
  explicit Relay(uint8_t pin) : pin_(pin) {}

  // Pastikan relay OFF saat start.
  void begin() { set(false); }

  // Nyalakan / matikan relay. Aman dipanggil dari callback Ticker.
  void set(bool on);

  bool isOn() const { return on_; }

 private:
  uint8_t pin_;
  volatile bool on_ = false;
};
