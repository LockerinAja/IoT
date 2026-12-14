#include "Storage.h"

#include <Arduino.h>
#include <LittleFS.h>
#include <coredecls.h>

namespace {

bool mounted = false;

// Header di depan setiap record biner.
struct RecordHeader {
  uint32_t magic;
  uint32_t length;
  uint32_t crc;
};

}  // namespace

namespace Storage {

bool begin() {
  mounted = LittleFS.begin();
  Serial.printf_P(PSTR("[STORAGE] LittleFS %s\n"), mounted ? "OK" : "GAGAL");
  return mounted;
}

bool ready() { return mounted; }

bool writeAtomic(const char* path, const void* data, size_t length) {
  if (!mounted) return false;
  char temp[40];
  snprintf(temp, sizeof(temp), "%s.tmp", path);
  File file = LittleFS.open(temp, "w");
  if (!file) return false;
  const size_t written = file.write(static_cast<const uint8_t*>(data), length);
  file.close();
  return written == length && LittleFS.rename(temp, path);
}

bool saveRecord(const char* path, uint32_t magic, const void* data, size_t length) {
  if (!mounted) return false;
  char temp[40];
  snprintf(temp, sizeof(temp), "%s.tmp", path);
  File file = LittleFS.open(temp, "w");
  if (!file) return false;
  const RecordHeader header{magic, static_cast<uint32_t>(length), crc32(data, length)};
  bool ok = file.write(reinterpret_cast<const uint8_t*>(&header), sizeof(header)) == sizeof(header);
  ok = ok && file.write(static_cast<const uint8_t*>(data), length) == length;
  file.close();
  return ok && LittleFS.rename(temp, path);
}

bool loadRecord(const char* path, uint32_t magic, void* data, size_t length) {
  if (!mounted) return false;
  File file = LittleFS.open(path, "r");
  if (!file) return false;
  RecordHeader header{};
  bool ok = file.read(reinterpret_cast<uint8_t*>(&header), sizeof(header)) == sizeof(header) &&
            header.magic == magic && header.length == length &&
            static_cast<size_t>(file.read(static_cast<uint8_t*>(data), length)) == length;
  file.close();
  return ok && crc32(data, length) == header.crc;
}

}  // namespace Storage
