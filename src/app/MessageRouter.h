#pragma once
// Membagi pesan MQTT masuk ke modul yang tepat: config, command, atau ping.
// Berjalan di dalam callback MQTT, jadi tidak boleh publish; publish dikerjakan di loop.
#include <stddef.h>

#include "BoxController.h"
#include "CommandHandler.h"
#include "Telemetry.h"
#include "storage/ConfigStore.h"
#include "storage/DeviceState.h"

class MessageRouter {
 public:
  MessageRouter(ConfigStore& config, DeviceState& state, BoxController& box, CommandHandler& commands,
                Telemetry& telemetry)
      : config_(config), state_(state), box_(box), commands_(commands), telemetry_(telemetry) {}

  // Terima satu pesan. suffix = topic tanpa "locker/{locId}/".
  void route(const char* suffix, const char* payload, size_t length);

  // Terapkan flag dari config yang sudah termuat (dipanggil juga saat boot).
  void applyConfigFlags();

 private:
  // Config baru: simpan, terapkan flag enabled/cooling, bersihkan PIN terpakai.
  void handleConfig(const char* payload);

  ConfigStore& config_;
  DeviceState& state_;
  BoxController& box_;
  CommandHandler& commands_;
  Telemetry& telemetry_;
};
