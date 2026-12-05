#pragma once
// Perintah sederhana lewat Serial Monitor (115200, akhiri dengan Enter).
//   lcd reset  -> inisialisasi ulang LCD
#include "Display.h"

class SerialConsole {
 public:
  explicit SerialConsole(Display& display) : display_(display) {}

  // Baca karakter yang masuk dan jalankan perintah saat Enter diterima.
  void tick();

 private:
  // Jalankan satu baris perintah.
  void execute(const char* line);

  Display& display_;
  char line_[32] = {};
  uint8_t length_ = 0;
};
