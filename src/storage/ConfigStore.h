#pragma once
// Menyimpan config dari backend (MQTT.md 5.2): flag box dan daftar PIN box ini.
// Payload mentah disimpan ke flash; di RAM hanya disimpan PIN dalam bentuk struct ringkas.
#include <stddef.h>
#include <stdint.h>

#include <ArduinoJson.h>

#include "config/AppConfig.h"
#include "protocol/Types.h"

class DeviceState;

class ConfigStore {
 public:
  enum class ApplyResult : uint8_t { Applied, Ignored, Invalid, StorageError };

  // Muat config terakhir dari flash saat boot. false bila belum ada / rusak.
  bool loadFromFlash();

  // Validasi payload config baru, simpan ke flash, lalu aktifkan.
  ApplyResult apply(const char* payload);

  // Cari PIN yang cocok, berlaku saat ini, dan (bila sekali pakai) belum terpakai.
  const PinEntry* findMatch(const char* pin, size_t length, int64_t now, const DeviceState& state) const;

  // true bila box ini punya booking berjalan: ada customer PIN yang berlaku pada waktu now.
  bool hasActiveBooking(int64_t now) const;

  // true bila pinId ada di config aktif (untuk membersihkan daftar PIN terpakai).
  bool contains(const uint8_t pinId[16]) const;

  bool loaded() const { return active_.revision > 0; }
  uint64_t revision() const { return active_.revision; }
  int64_t generatedAt() const { return active_.generatedAt; }
  bool boxEnabled() const { return active_.enabled; }
  bool boxCooling() const { return active_.cooling; }
  uint8_t pinCount() const { return active_.pinCount; }

 private:
  struct Snapshot {
    uint64_t revision;
    int64_t generatedAt;
    bool enabled;
    bool cooling;
    uint8_t pinCount;
    PinEntry pins[AppConfig::MAX_PINS];
  };

  // Ubah dokumen JSON config ke snapshot. false bila tidak sesuai kontrak.
  static bool readSnapshot(const JsonDocument& doc, Snapshot& out);

  // Snapshot aktif statis; snapshot baru dibuat sementara di heap saat parse (±1 KB, langsung dibebaskan).
  Snapshot active_ = {};
};
