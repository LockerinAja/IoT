#include "TimeSync.h"

#include <Arduino.h>
#include <time.h>

namespace {
constexpr time_t VALID_AFTER = 1700000000;  // Nov 2023; nilai lebih kecil = belum sinkron
}

namespace TimeSync {

void begin() { configTime(0, 0, "pool.ntp.org", "time.google.com"); }

bool synced() { return time(nullptr) >= VALID_AFTER; }

int64_t now() {
  const time_t value = time(nullptr);
  return value >= VALID_AFTER ? static_cast<int64_t>(value) : 0;
}

}  // namespace TimeSync
