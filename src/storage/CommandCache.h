#pragma once
// Ingat 32 command terakhir (MQTT.md 5.1) supaya command ganda tidak dijalankan dua kali,
// plus status "sudah terkirim" untuk mengirim ulang hasil setelah reconnect.
#include <stdint.h>

#include "config/AppConfig.h"
#include "protocol/Types.h"

class CommandCache {
 public:
  // Muat cache dari flash (bila ada).
  void load();

  // Cari hasil tersimpan untuk commandId. false bila belum pernah diproses.
  bool find(const char* commandId, CommandResult& out) const;

  // Simpan hasil command baru (belum terkirim) dan tulis ke flash.
  bool remember(const CommandResult& result);

  // Ambil satu hasil yang belum terkirim. false bila semua sudah terkirim.
  bool nextUndelivered(CommandResult& out) const;

  // Tandai hasil sudah terkirim ke backend.
  void markDelivered(const char* commandId);

 private:
  struct Entry {
    uint8_t commandId[16];
    uint8_t boxId[16];
    int64_t timestamp;
    bool used;
    bool ok;
    bool delivered;
    CommandError error;
  };

  struct Data {
    uint8_t next;  // slot yang akan ditimpa berikutnya
    Entry entries[AppConfig::COMMAND_CACHE_SIZE];
  };

  // Ubah entry biner kembali menjadi CommandResult.
  static void toResult(const Entry& entry, CommandResult& out);

  // Index entry dengan commandId tertentu, -1 bila tidak ada.
  int indexOf(const char* commandId) const;

  Data data_ = {};
};
