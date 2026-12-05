#include "EventQueue.h"

#include <LittleFS.h>

#include "Storage.h"
#include "config/AppConfig.h"

namespace {
constexpr const char* QUEUE_PATH = "/events.bin";
constexpr uint32_t QUEUE_MAGIC = 0x45565131;  // "EVQ1"
constexpr uint8_t CAPACITY = AppConfig::EVENT_QUEUE_SIZE;
}  // namespace

bool EventQueue::begin() {
  if (!Storage::ready()) return false;
  const size_t expectedSize = slotOffset(CAPACITY);

  File file = LittleFS.open(QUEUE_PATH, "r");
  if (file) {
    const bool valid = file.size() == expectedSize &&
                       file.read(reinterpret_cast<uint8_t*>(&header_), sizeof(header_)) == sizeof(header_) &&
                       header_.magic == QUEUE_MAGIC && header_.head < CAPACITY && header_.count <= CAPACITY;
    file.close();
    if (valid) return ready_ = true;
  }

  // File belum ada / rusak / versi lama: buat baru dengan ukuran penuh sekali saja.
  file = LittleFS.open(QUEUE_PATH, "w");
  if (!file) return false;
  header_ = {QUEUE_MAGIC, 0, 0};
  file.write(reinterpret_cast<const uint8_t*>(&header_), sizeof(header_));
  const EventRecord blank{};
  for (uint8_t i = 0; i < CAPACITY; ++i) file.write(reinterpret_cast<const uint8_t*>(&blank), sizeof(blank));
  const bool ok = file.size() == expectedSize;
  file.close();
  return ready_ = ok;
}

bool EventQueue::push(const EventRecord& event) {
  if (!ready_) return false;
  if (header_.count == CAPACITY) {  // penuh: buang yang paling lama
    header_.head = (header_.head + 1) % CAPACITY;
    --header_.count;
  }
  const uint8_t slot = (header_.head + header_.count) % CAPACITY;

  File file = LittleFS.open(QUEUE_PATH, "r+");
  if (!file) return false;
  const bool ok = file.seek(slotOffset(slot)) &&
                  file.write(reinterpret_cast<const uint8_t*>(&event), sizeof(event)) == sizeof(event);
  file.close();
  if (!ok) return false;
  ++header_.count;
  return writeHeader();
}

bool EventQueue::peek(EventRecord& out) {
  if (!ready_ || header_.count == 0) return false;
  File file = LittleFS.open(QUEUE_PATH, "r");
  if (!file) return false;
  const bool ok = file.seek(slotOffset(header_.head)) &&
                  file.read(reinterpret_cast<uint8_t*>(&out), sizeof(out)) == sizeof(out);
  file.close();
  return ok;
}

bool EventQueue::pop() {
  if (!ready_ || header_.count == 0) return false;
  header_.head = (header_.head + 1) % CAPACITY;
  --header_.count;
  return writeHeader();
}

bool EventQueue::writeHeader() {
  File file = LittleFS.open(QUEUE_PATH, "r+");
  if (!file) return false;
  const bool ok = file.write(reinterpret_cast<const uint8_t*>(&header_), sizeof(header_)) == sizeof(header_);
  file.close();
  return ok;
}

uint32_t EventQueue::slotOffset(uint8_t index) {
  return sizeof(Header) + static_cast<uint32_t>(index) * sizeof(EventRecord);
}
