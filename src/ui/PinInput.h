#pragma once
// Penampung ketikan PIN dari keypad: digit/A-D ditambah, '*' hapus satu, '#' kirim.
// Input hilang otomatis bila tidak ada tombol selama timeout. Murni logika.
#include <stddef.h>
#include <stdint.h>

class PinInput {
 public:
  static constexpr size_t MAX_LENGTH = 10;

  // Proses satu tombol. Mengembalikan true bila '#' ditekan (PIN siap dicek via text()).
  bool press(char key, uint32_t nowMs) {
    lastKeyAt_ = nowMs;
    if (key == '#') return true;
    if (key == '*') {
      if (length_) text_[--length_] = '\0';
    } else if (length_ < MAX_LENGTH) {
      text_[length_++] = key;
      text_[length_] = '\0';
    }
    return false;
  }

  // Hapus input bila sudah terlalu lama tidak ada tombol.
  void expire(uint32_t nowMs, uint32_t timeoutMs) {
    if (length_ && nowMs - lastKeyAt_ >= timeoutMs) clear();
  }

  // Kosongkan input.
  void clear() {
    length_ = 0;
    text_[0] = '\0';
  }

  const char* text() const { return text_; }
  size_t length() const { return length_; }

 private:
  char text_[MAX_LENGTH + 1] = {};
  size_t length_ = 0;
  uint32_t lastKeyAt_ = 0;
};
