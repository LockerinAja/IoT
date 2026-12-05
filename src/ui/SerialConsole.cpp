#include "SerialConsole.h"

#include <Arduino.h>
#include <string.h>

void SerialConsole::tick() {
  while (Serial.available()) {
    const char c = static_cast<char>(Serial.read());
    if (c == '\r') continue;
    if (c != '\n') {
      if (length_ < sizeof(line_) - 1) line_[length_++] = c;
      continue;
    }
    line_[length_] = '\0';
    execute(line_);
    length_ = 0;
  }
}

void SerialConsole::execute(const char* line) {
  if (strcmp(line, "lcd reset") == 0) {
    Serial.println(display_.begin() ? F("[LCD] diinisialisasi ulang") : F("[LCD] tidak terdeteksi di 0x27"));
  } else if (line[0]) {
    Serial.println(F("Perintah: lcd reset"));
  }
}
