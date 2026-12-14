#pragma once
// Keypad 4x4 lewat PCF8574 (I2C). P0..P3 = baris, P4..P7 = kolom.
// Satu tekanan hanya dilaporkan sekali sampai tombol dilepas; tekan banyak tombol diabaikan.
#include <stdint.h>

class Keypad {
 public:
  // Cek keberadaan PCF8574. Wire harus sudah di-begin.
  bool begin();

  // Kembalikan karakter tombol yang BARU ditekan, atau 0 bila tidak ada.
  char poll(uint32_t nowMs);

  bool present() const { return present_; }

 private:
  // Pindai seluruh matriks. Hasil: jumlah tombol tertekan, key = tombol terakhir.
  int scan(char& key);

  bool present_ = false;
  bool released_ = true;
  uint32_t polledAt_ = 0;
};
