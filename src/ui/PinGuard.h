#pragma once
// Pengaman keypad: setelah sejumlah PIN salah, keypad dikunci beberapa menit.
// Memakai detik UTC supaya batas waktu tetap berlaku setelah reboot. Murni logika.
#include <stdint.h>

class PinGuard {
 public:
  PinGuard(uint8_t limit, uint32_t lockSeconds) : limit_(limit), lockSeconds_(lockSeconds) {}

  // Pulihkan dari state tersimpan. Data tidak masuk akal diabaikan.
  void restore(uint8_t failures, int64_t until) {
    if (failures > limit_ || until < 0) return;
    failures_ = failures;
    until_ = until;
  }

  // true bila keypad sedang terkunci.
  bool blocked(int64_t now) const { return until_ > 0 && now < until_; }

  // Sisa detik lockout (0 bila tidak terkunci).
  uint32_t remaining(int64_t now) const { return blocked(now) ? static_cast<uint32_t>(until_ - now) : 0; }

  // Lepas lockout yang sudah lewat. true bila ada perubahan.
  bool expire(int64_t now) {
    if (until_ == 0 || now < until_) return false;
    reset();
    return true;
  }

  // Catat PIN salah. true bila percobaan ini memicu lockout baru.
  bool reject(int64_t now) {
    if (now <= 0 || blocked(now)) return false;
    if (++failures_ < limit_) return false;
    failures_ = limit_;
    until_ = now + lockSeconds_;
    return true;
  }

  // PIN benar / reset manual: hitungan kembali nol.
  void reset() {
    failures_ = 0;
    until_ = 0;
  }

  uint8_t failures() const { return failures_; }
  int64_t until() const { return until_; }

 private:
  uint8_t limit_;
  uint32_t lockSeconds_;
  uint8_t failures_ = 0;
  int64_t until_ = 0;
};
