#pragma once
// Shortcut keypad khusus demo. Hanya di-build bila ENABLE_DEMO_SHORTCUTS = 1 (AppConfig.h).
//   123#  -> restart ESP (output dimatikan dulu)
//   ###   -> saat keypad terkunci: hapus lockout; selain itu: inisialisasi ulang LCD
//   ***   -> nyalakan pendingin 5 detik (tes relay/fan/peltier)
// Tidak ada autentikasi: siapa pun di depan keypad bisa memakainya.
#include "config/AppConfig.h"

#if ENABLE_DEMO_SHORTCUTS
#include <stdint.h>

class DemoShortcuts {
 public:
  enum class Action : uint8_t { None, Restart, ClearLockout, ReinitLcd, CoolingTest };

  // Periksa tombol sebelum diproses sebagai PIN. currentInput = ketikan PIN sebelum tombol ini.
  Action onKey(char key, const char* currentInput, bool lockedOut, uint32_t nowMs);

 private:
  char repeatKey_ = 0;
  uint8_t repeatCount_ = 0;
  uint32_t repeatAt_ = 0;
};
#endif
