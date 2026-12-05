#pragma once
// Menjalankan command dari backend (MQTT.md 5.1) dan mengirim command-result.
// Command diterima di callback MQTT, diantrekan, lalu diproses di loop (bukan di callback).
#include "BoxController.h"
#include "config/AppConfig.h"
#include "storage/CommandCache.h"
#include "storage/DeviceState.h"

class CommandHandler {
 public:
  CommandHandler(CommandCache& cache, DeviceState& state, BoxController& box) : cache_(cache), state_(state), box_(box) {}

  // Masukkan command ke antrean (dipanggil dari callback MQTT). false bila antrean penuh.
  bool enqueue(const CommandMessage& command);

  // Proses satu command dari antrean. Panggil setiap loop.
  void processNext();

  // Kirim ulang satu hasil yang belum terkirim (mis. setelah reconnect).
  void flushPending();

 private:
  // Tentukan error (kedaluwarsa, box salah, tidak dikenal) sebelum menjalankan aksi.
  CommandError validate(const CommandMessage& command, int64_t now) const;

  // Jalankan aksi command yang sudah lolos validasi.
  void execute(const CommandMessage& command);

  // Kirim hasil ke backend lalu tandai terkirim bila sukses.
  void publish(const CommandResult& result);

  CommandCache& cache_;
  DeviceState& state_;
  BoxController& box_;
  CommandMessage inbox_[AppConfig::COMMAND_INBOX_SIZE] = {};
  uint8_t inboxHead_ = 0;
  uint8_t inboxCount_ = 0;
};
