#pragma once
// Alur akses lewat keypad: ketik PIN, cek ke daftar PIN tersimpan (bekerja walau offline),
// buka kunci bila cocok, dan kunci keypad setelah terlalu banyak PIN salah.
#include "BoxController.h"
#include "EventReporter.h"
#include "demo/DemoShortcuts.h"
#include "storage/ConfigStore.h"
#include "storage/DeviceState.h"
#include "ui/Display.h"
#include "ui/Keypad.h"
#include "ui/PinInput.h"
#include "ui/PinGuard.h"

class AccessController {
 public:
  AccessController(Keypad& keypad, Display& display, const ConfigStore& config, DeviceState& state,
                   EventReporter& events, BoxController& box);

  // Pulihkan lockout tersimpan. Panggil setelah DeviceState dimuat.
  void begin();

  // Baca keypad dan proses ketikan. Panggil setiap loop.
  void tick(uint32_t nowMs);

  // Sisa detik lockout untuk ditampilkan (0 bila tidak terkunci).
  uint32_t lockoutSeconds() const;

  // Ketikan PIN yang sedang berlangsung (untuk LCD).
  const char* input() const { return entry_.text(); }

  // true bila keypad bisa menerima PIN sekarang.
  bool usable() const;

 private:
  // Proses satu tombol yang baru ditekan.
  void handleKey(char key, uint32_t nowMs);

  // Cek PIN yang dikirim dengan '#'.
  void submit(uint32_t nowMs);

  // PIN salah: tambah hitungan, mungkin mulai lockout.
  void reject(int64_t now, uint32_t nowMs);

  // Simpan hitungan/lockout ke flash.
  void persistGuard();

#if ENABLE_DEMO_SHORTCUTS
  // Jalankan aksi shortcut demo. true bila tombol sudah dipakai oleh shortcut.
  bool runDemoAction(DemoShortcuts::Action action, uint32_t nowMs);
  DemoShortcuts demo_;
#endif

  Keypad& keypad_;
  Display& display_;
  const ConfigStore& config_;
  DeviceState& state_;
  EventReporter& events_;
  BoxController& box_;
  PinInput entry_;
  PinGuard guard_;
};
