#include "Keypad.h"

#include <Wire.h>

#include "config/AppConfig.h"

namespace {
const char KEYMAP[] = "123A456B789C*0#D";
}

bool Keypad::begin() {
  Wire.beginTransmission(AppConfig::I2C_ADDR_KEYPAD);
  present_ = Wire.endTransmission() == 0;
  return present_;
}

char Keypad::poll(uint32_t nowMs) {
  if (!present_ || nowMs - polledAt_ < AppConfig::KEYPAD_POLL_MS) return 0;
  polledAt_ = nowMs;

  char key = 0;
  const int pressed = scan(key);
  if (pressed == 0) {
    released_ = true;
    return 0;
  }
  // Error I2C atau beberapa tombol sekaligus: tunggu sampai semua dilepas.
  if (pressed != 1 || !released_) {
    released_ = false;
    return 0;
  }
  released_ = false;
  return key;
}

int Keypad::scan(char& key) {
  using AppConfig::I2C_ADDR_KEYPAD;
  int count = 0;
  for (uint8_t row = 0; row < 4; ++row) {
    Wire.beginTransmission(I2C_ADDR_KEYPAD);
    Wire.write(static_cast<uint8_t>(0xFF & ~(1 << row)));  // tarik satu baris ke LOW
    if (Wire.endTransmission() != 0 || Wire.requestFrom(I2C_ADDR_KEYPAD, static_cast<uint8_t>(1)) != 1) return -1;
    const uint8_t bits = Wire.read();
    for (uint8_t column = 0; column < 4; ++column) {
      if (!(bits & (1 << (column + 4)))) {
        key = KEYMAP[row * 4 + column];
        ++count;
      }
    }
  }
  Wire.beginTransmission(I2C_ADDR_KEYPAD);
  Wire.write(static_cast<uint8_t>(0xFF));  // lepas semua baris
  Wire.endTransmission();
  return count;
}
