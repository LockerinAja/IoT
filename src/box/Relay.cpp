#include "Relay.h"

#include "config/AppConfig.h"

void Relay::set(bool on) {
  if (on) {
    digitalWrite(pin_, LOW);  // tulis level dulu supaya tidak ada kedip HIGH saat ganti mode
    pinMode(pin_, OUTPUT);
  } else if (AppConfig::RELAY_OFF_FLOATING) {
    pinMode(pin_, INPUT);
  } else {
    digitalWrite(pin_, HIGH);
    pinMode(pin_, OUTPUT);
  }
  on_ = on;
}
