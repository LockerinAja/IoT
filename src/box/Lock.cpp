#include "Lock.h"

void Lock::unlockFor(uint32_t durationMs) {
  relay_.set(true);
  // Callback hanya mengubah GPIO: tanpa alokasi, jaringan, atau flash.
  relockTimer_.once_ms(durationMs, [this]() { relay_.set(false); });
}

void Lock::lockNow() {
  relockTimer_.detach();
  relay_.set(false);
}
