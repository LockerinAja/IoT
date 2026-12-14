#pragma once
// Solenoid kunci pintu. Dibuka sebentar lalu dikunci otomatis lewat Ticker,
// sehingga tetap terkunci walau loop sedang tertahan (mis. handshake TLS).
#include <Ticker.h>

#include "Relay.h"

class Lock {
 public:
  explicit Lock(uint8_t pin) : relay_(pin) {}

  // Kunci saat start.
  void begin() { relay_.begin(); }

  // Buka kunci selama durationMs lalu kunci lagi otomatis.
  void unlockFor(uint32_t durationMs);

  // Kunci sekarang juga dan batalkan timer.
  void lockNow();

  bool isLocked() const { return !relay_.isOn(); }

 private:
  Relay relay_;
  Ticker relockTimer_;
};
