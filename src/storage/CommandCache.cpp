#include "CommandCache.h"

#include <string.h>

#include "Storage.h"

namespace {
constexpr const char* CACHE_PATH = "/commands.bin";
constexpr uint32_t CACHE_MAGIC = 0x434D4431;  // "CMD1"
}  // namespace

void CommandCache::load() {
  Data loaded;
  if (Storage::loadRecord(CACHE_PATH, CACHE_MAGIC, &loaded, sizeof(loaded))) data_ = loaded;
}

bool CommandCache::find(const char* commandId, CommandResult& out) const {
  const int index = indexOf(commandId);
  if (index < 0) return false;
  toResult(data_.entries[index], out);
  return true;
}

bool CommandCache::remember(const CommandResult& result) {
  Entry& entry = data_.entries[data_.next];
  if (!Uuid::toBytes(result.commandId, entry.commandId) || !Uuid::toBytes(result.boxId, entry.boxId)) return false;
  entry.timestamp = result.timestamp;
  entry.used = true;
  entry.ok = result.ok;
  entry.delivered = false;
  entry.error = result.error;
  data_.next = (data_.next + 1) % AppConfig::COMMAND_CACHE_SIZE;
  return Storage::saveRecord(CACHE_PATH, CACHE_MAGIC, &data_, sizeof(data_));
}

bool CommandCache::nextUndelivered(CommandResult& out) const {
  for (const Entry& entry : data_.entries) {
    if (entry.used && !entry.delivered) {
      toResult(entry, out);
      return true;
    }
  }
  return false;
}

void CommandCache::markDelivered(const char* commandId) {
  const int index = indexOf(commandId);
  if (index < 0 || data_.entries[index].delivered) return;
  data_.entries[index].delivered = true;
  Storage::saveRecord(CACHE_PATH, CACHE_MAGIC, &data_, sizeof(data_));
}

void CommandCache::toResult(const Entry& entry, CommandResult& out) {
  Uuid::fromBytes(entry.commandId, out.commandId);
  Uuid::fromBytes(entry.boxId, out.boxId);
  out.ok = entry.ok;
  out.error = entry.error;
  out.timestamp = entry.timestamp;
}

int CommandCache::indexOf(const char* commandId) const {
  uint8_t id[16];
  if (!Uuid::toBytes(commandId, id)) return -1;
  for (int i = 0; i < AppConfig::COMMAND_CACHE_SIZE; ++i)
    if (data_.entries[i].used && memcmp(data_.entries[i].commandId, id, 16) == 0) return i;
  return -1;
}
