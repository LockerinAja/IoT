#include "DemoShortcuts.h"

#if ENABLE_DEMO_SHORTCUTS
#include <string.h>

namespace {
constexpr uint32_t REPEAT_WINDOW_MS = 2000;  // jeda maksimal antar-tekanan berulang
}

DemoShortcuts::Action DemoShortcuts::onKey(char key, const char* currentInput, bool lockedOut, uint32_t nowMs) {
  if (key == '#' && strcmp(currentInput, "123") == 0) return Action::Restart;

  // Hitung tekanan berulang '#' atau '*' dengan input PIN kosong.
  const bool repeatable = (key == '#' || key == '*') && currentInput[0] == '\0';
  if (!repeatable) {
    repeatCount_ = 0;
    return Action::None;
  }
  if (key != repeatKey_ || nowMs - repeatAt_ > REPEAT_WINDOW_MS) repeatCount_ = 0;
  repeatKey_ = key;
  repeatAt_ = nowMs;
  if (++repeatCount_ < 3) return Action::None;

  repeatCount_ = 0;
  if (key == '*') return Action::CoolingTest;
  return lockedOut ? Action::ClearLockout : Action::ReinitLcd;
}
#endif
