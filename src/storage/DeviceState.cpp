#include "DeviceState.h"

#include <string.h>

#include "ConfigStore.h"
#include "Storage.h"

namespace {
constexpr const char* STATE_PATH = "/state.bin";
constexpr uint32_t STATE_MAGIC = 0x53544132;  // "STA2" (format baru tanpa suppress)
}  // namespace

void DeviceState::load() {
  Data loaded;
  if (Storage::loadRecord(STATE_PATH, STATE_MAGIC, &loaded, sizeof(loaded))) data_ = loaded;
}

bool DeviceState::save() { return Storage::saveRecord(STATE_PATH, STATE_MAGIC, &data_, sizeof(data_)); }

bool DeviceState::applyEnabled(bool enabled, int64_t timestamp) {
  if (timestamp <= 0 || timestamp < data_.enabledAt) return false;  // info lebih lama, abaikan
  const bool changed = data_.enabled != enabled || data_.enabledAt != timestamp;
  data_.enabled = enabled;
  data_.enabledAt = timestamp;
  return changed;
}

void DeviceState::setLockout(uint8_t failures, int64_t until) {
  data_.lockoutFailures = failures;
  data_.lockoutUntil = until;
}

void DeviceState::markPinUsed(const uint8_t pinId[16]) {
  if (isPinUsed(pinId)) return;
  if (data_.usedCount == AppConfig::MAX_USED_PINS) {
    // Penuh: geser, buang catatan paling lama.
    memmove(data_.usedPins[0], data_.usedPins[1], sizeof(data_.usedPins[0]) * (AppConfig::MAX_USED_PINS - 1));
    --data_.usedCount;
  }
  memcpy(data_.usedPins[data_.usedCount++], pinId, 16);
}

bool DeviceState::isPinUsed(const uint8_t pinId[16]) const {
  for (uint8_t i = 0; i < data_.usedCount; ++i)
    if (memcmp(data_.usedPins[i], pinId, 16) == 0) return true;
  return false;
}

void DeviceState::prunePins(const ConfigStore& config) {
  uint8_t kept = 0;
  for (uint8_t i = 0; i < data_.usedCount; ++i)
    if (config.contains(data_.usedPins[i])) memmove(data_.usedPins[kept++], data_.usedPins[i], 16);
  data_.usedCount = kept;
}
