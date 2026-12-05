#include "MessageRouter.h"

#include <Arduino.h>
#include <string.h>

#include "protocol/Messages.h"

void MessageRouter::route(const char* suffix, const char* payload, size_t length) {
  (void)length;  // payload sudah diakhiri '\0' oleh library MQTT

  if (strcmp(suffix, "config") == 0) {
    handleConfig(payload);
  } else if (strcmp(suffix, "command") == 0) {
    CommandMessage command;
    if (Messages::parseCommand(payload, command)) commands_.enqueue(command);
    else Serial.println(F("[CMD] pesan command tidak valid, dibuang"));
  } else if (strcmp(suffix, "ping") == 0) {
    char pingId[Uuid::TEXT_SIZE];
    if (Messages::parsePing(payload, pingId)) telemetry_.queuePong(pingId);
  }
}

void MessageRouter::applyConfigFlags() {
  if (!config_.loaded()) return;
  state_.applyEnabled(config_.boxEnabled(), config_.generatedAt());
  state_.prunePins(config_);
}

void MessageRouter::handleConfig(const char* payload) {
  const bool coolingBefore = config_.boxCooling();
  const ConfigStore::ApplyResult result = config_.apply(payload);

  switch (result) {
    case ConfigStore::ApplyResult::Applied:
      applyConfigFlags();
      box_.applyCoolingConfig(config_.boxCooling(), config_.boxCooling() != coolingBefore);
      state_.save();
      Serial.printf_P(PSTR("[CONFIG] diterapkan: pin=%u enabled=%d cooling=%d heap=%u\n"), config_.pinCount(),
                      state_.enabled(), config_.boxCooling(), ESP.getFreeHeap());
      break;
    case ConfigStore::ApplyResult::Ignored:
      break;  // revisi sama / lebih lama (mis. pesan retained saat reconnect)
    case ConfigStore::ApplyResult::Invalid:
      Serial.println(F("[CONFIG] config tidak valid, dibuang"));
      break;
    case ConfigStore::ApplyResult::StorageError:
      Serial.println(F("[CONFIG] gagal menyimpan config ke flash"));
      break;
  }
}
