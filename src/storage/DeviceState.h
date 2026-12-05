#pragma once
// State kecil perangkat yang harus bertahan setelah reboot:
// enabled/deactivated, lockout keypad, dan PIN sekali pakai yang sudah dipakai.
#include <stdint.h>

#include "config/AppConfig.h"

class ConfigStore;

class DeviceState {
 public:
  // Muat dari flash; bila tidak ada, pakai nilai awal (enabled, tidak ada lockout).
  void load();

  // Simpan ke flash. false bila gagal menulis.
  bool save();

  // Terapkan enabled dari config atau command; yang timestamp-nya lebih baru yang menang.
  bool applyEnabled(bool enabled, int64_t timestamp);
  bool enabled() const { return data_.enabled; }

  // Simpan hitungan salah PIN dan akhir lockout (detik epoch).
  void setLockout(uint8_t failures, int64_t until);
  uint8_t lockoutFailures() const { return data_.lockoutFailures; }
  int64_t lockoutUntil() const { return data_.lockoutUntil; }

  // Catat PIN sekali pakai yang sudah dipakai.
  void markPinUsed(const uint8_t pinId[16]);
  bool isPinUsed(const uint8_t pinId[16]) const;

  // Buang catatan PIN terpakai yang sudah tidak ada di config aktif.
  void prunePins(const ConfigStore& config);

 private:
  struct Data {
    bool enabled;
    uint8_t lockoutFailures;
    uint8_t usedCount;
    int64_t enabledAt;
    int64_t lockoutUntil;
    uint8_t usedPins[AppConfig::MAX_USED_PINS][16];
  };

  Data data_ = {true, 0, 0, 0, 0, {}};
};
