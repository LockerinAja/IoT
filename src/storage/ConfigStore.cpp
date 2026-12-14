#include "ConfigStore.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <string.h>

#include <memory>
#include <new>

#include "DeviceState.h"
#include "Storage.h"
#include "config/Secrets.h"

namespace {

constexpr const char* CONFIG_PATH = "/config.json";

// Isi satu PinEntry dari objek JSON. false bila ada field yang tidak valid.
bool readPin(JsonObjectConst pin, PinEntry& out) {
  const char* type = pin["type"] | "";
  const bool delivery = strcmp(type, "delivery") == 0;
  if (!delivery && strcmp(type, "customer") != 0) return false;
  if (!pin["singleUse"].is<bool>()) return false;

  out.type = delivery ? PinType::Delivery : PinType::Customer;
  out.singleUse = pin["singleUse"].as<bool>();
  out.validFrom = IsoTime::parse(pin["validFrom"] | "");
  out.validTo = IsoTime::parse(pin["validTo"] | "");

  return Uuid::toBytes(pin["pinId"] | "", out.pinId) &&
         PinHash::decodeHex(pin["salt"] | "", out.salt, PinHash::SALT_BYTES) &&
         PinHash::decodeHex(pin["hash"] | "", out.hash, PinHash::HASH_BYTES) && out.validFrom > 0 &&
         out.validTo > out.validFrom && (!delivery || out.singleUse);
}

}  // namespace

bool ConfigStore::loadFromFlash() {
  if (!Storage::ready()) return false;
  File file = LittleFS.open(CONFIG_PATH, "r");
  if (!file) return false;
  std::unique_ptr<Snapshot> loaded(new (std::nothrow) Snapshot());
  JsonDocument doc;
  const bool parsed = loaded && !deserializeJson(doc, file);  // dibaca langsung dari file, tanpa salinan
  file.close();
  if (!parsed || !readSnapshot(doc, *loaded)) return false;
  active_ = *loaded;
  return true;
}

ConfigStore::ApplyResult ConfigStore::apply(const char* payload) {
  std::unique_ptr<Snapshot> incoming(new (std::nothrow) Snapshot());
  if (!incoming) return ApplyResult::StorageError;
  {
    JsonDocument doc;
    if (deserializeJson(doc, payload) || !readSnapshot(doc, *incoming)) return ApplyResult::Invalid;
  }  // dokumen JSON dibebaskan sebelum menulis flash
  if (incoming->revision <= active_.revision) {  // config lama / sama (mis. retained saat reconnect)
    Serial.printf_P(PSTR("[CONFIG] diabaikan: revisi %lu <= tersimpan %lu (detik)\n"),
                    static_cast<unsigned long>(incoming->revision / 1000),
                    static_cast<unsigned long>(active_.revision / 1000));
    return ApplyResult::Ignored;
  }
  if (!Storage::writeAtomic(CONFIG_PATH, payload, strlen(payload))) return ApplyResult::StorageError;
  active_ = *incoming;
  return ApplyResult::Applied;
}

bool ConfigStore::readSnapshot(const JsonDocument& doc, Snapshot& out) {
  if (doc["v"].as<int>() != 1) return false;
  if (!doc["revision"].is<uint64_t>() || !doc["box"].is<JsonArrayConst>() || !doc["pin"].is<JsonArrayConst>())
    return false;

  out = Snapshot{};
  out.revision = doc["revision"].as<uint64_t>();
  out.generatedAt = IsoTime::parse(doc["generatedAt"] | "");
  if (out.revision == 0 || out.generatedAt == 0) return false;

  // Flag box ini. Config wajib memuat box kita.
  bool foundBox = false;
  for (JsonObjectConst box : doc["box"].as<JsonArrayConst>()) {
    if (strcmp(box["boxId"] | "", BOX_ID) != 0) continue;
    if (!box["enabled"].is<bool>() || !box["cooling"].is<bool>()) return false;
    out.enabled = box["enabled"].as<bool>();
    out.cooling = box["cooling"].as<bool>();
    foundBox = true;
  }
  if (!foundBox) return false;

  // PIN: hanya milik box ini yang disimpan. Satu entri rusak = seluruh config ditolak.
  for (JsonObjectConst pin : doc["pin"].as<JsonArrayConst>()) {
    if (strcmp(pin["boxId"] | "", BOX_ID) != 0) continue;
    if (out.pinCount >= AppConfig::MAX_PINS) {
      Serial.printf_P(PSTR("[CONFIG] PIN melebihi %u, sisanya diabaikan\n"), AppConfig::MAX_PINS);
      break;
    }
    if (!readPin(pin, out.pins[out.pinCount])) return false;
    ++out.pinCount;
  }
  return true;
}

const PinEntry* ConfigStore::findMatch(const char* pin, size_t length, int64_t now,
                                       const DeviceState& state) const {
  uint8_t digest[PinHash::HASH_BYTES];
  for (uint8_t i = 0; i < active_.pinCount; ++i) {
    const PinEntry& entry = active_.pins[i];
    if (now < entry.validFrom || now >= entry.validTo) continue;
    if (entry.singleUse && state.isPinUsed(entry.pinId)) continue;
    PinHash::compute(entry.salt, pin, length, digest);
    if (PinHash::equals(digest, entry.hash)) return &entry;
  }
  return nullptr;
}

bool ConfigStore::hasActiveBooking(int64_t now) const {
  if (now <= 0) return false;  // jam belum sinkron: anggap tidak ada booking
  for (uint8_t i = 0; i < active_.pinCount; ++i) {
    const PinEntry& entry = active_.pins[i];
    if (entry.type == PinType::Customer && now >= entry.validFrom && now < entry.validTo) return true;
  }
  return false;
}

bool ConfigStore::contains(const uint8_t pinId[16]) const {
  for (uint8_t i = 0; i < active_.pinCount; ++i)
    if (memcmp(active_.pins[i].pinId, pinId, 16) == 0) return true;
  return false;
}
