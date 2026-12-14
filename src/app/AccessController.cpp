#include "AccessController.h"

#include <Arduino.h>
#include <string.h>

#include "config/AppConfig.h"
#include "net/TimeSync.h"

namespace {

// PIN harus 10 karakter dari 0-9 dan A-D (MQTT.md bagian 6).
bool wellFormed(const char* pin, size_t length) {
  if (length != AppConfig::PIN_LENGTH) return false;
  for (size_t i = 0; i < length; ++i) {
    const char c = pin[i];
    if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'D'))) return false;
  }
  return true;
}

}  // namespace

AccessController::AccessController(Keypad& keypad, Display& display, const ConfigStore& config, DeviceState& state,
                                   EventReporter& events, BoxController& box)
    : keypad_(keypad),
      display_(display),
      config_(config),
      state_(state),
      events_(events),
      box_(box),
      guard_(AppConfig::LOCKOUT_ATTEMPTS, AppConfig::LOCKOUT_SECONDS) {}

void AccessController::begin() { guard_.restore(state_.lockoutFailures(), state_.lockoutUntil()); }

void AccessController::tick(uint32_t nowMs) {
  const int64_t now = TimeSync::now();
  if (now && guard_.expire(now)) persistGuard();
  entry_.expire(nowMs, AppConfig::PIN_INPUT_TIMEOUT_MS);

  const char key = keypad_.poll(nowMs);
  if (key) handleKey(key, nowMs);
}

uint32_t AccessController::lockoutSeconds() const {
  const int64_t now = TimeSync::now();
  return now ? guard_.remaining(now) : 0;
}

bool AccessController::usable() const {
  const int64_t now = TimeSync::now();
  return now && config_.loaded() && state_.enabled() && !guard_.blocked(now);
}

void AccessController::handleKey(char key, uint32_t nowMs) {
#if ENABLE_DEMO_SHORTCUTS
  const bool lockedOut = guard_.blocked(TimeSync::now());
  if (runDemoAction(demo_.onKey(key, entry_.text(), lockedOut, nowMs), nowMs)) return;
#endif

  if (lockoutSeconds()) {  // LCD sudah menampilkan KEYPAD LOCKED
    entry_.clear();
    return;
  }
  display_.clearFlash();
  if (!entry_.press(key, nowMs) || entry_.length() == 0) return;  // '#' tanpa isi diabaikan

  if (!usable()) {  // belum siap (jam/config) atau box di-deactivate
    entry_.clear();
    display_.flash(!TimeSync::now() || !config_.loaded() ? "WAIT TIME/CONFIG" : "DISABLED", nowMs);
    return;
  }
  submit(nowMs);
}

void AccessController::submit(uint32_t nowMs) {
  const size_t length = entry_.length();
  char pin[PinInput::MAX_LENGTH + 1];
  memcpy(pin, entry_.text(), length + 1);
  entry_.clear();
  const int64_t now = TimeSync::now();

  const PinEntry* match = wellFormed(pin, length) ? config_.findMatch(pin, length, now, state_) : nullptr;
  memset(pin, 0, sizeof(pin));  // jangan tinggalkan PIN di RAM
  if (!match) {
    reject(now, nowMs);
    return;
  }

  if (match->singleUse) state_.markPinUsed(match->pinId);
  guard_.reset();
  persistGuard();
  events_.pinUsed(match->pinId, match->type);
  box_.unlock();
  display_.flash("ACCESS GRANTED", nowMs);
  Serial.println(F("[ACCESS] PIN diterima, kunci dibuka"));  // PIN tidak pernah dicetak
}

void AccessController::reject(int64_t now, uint32_t nowMs) {
  const bool lockoutStarted = guard_.reject(now);
  persistGuard();
  if (lockoutStarted) {
    events_.keypadLockout(guard_.until(), guard_.failures());
    Serial.println(F("[ACCESS] terlalu banyak PIN salah, keypad dikunci"));
    return;
  }
  display_.flash("ACCESS DENIED", nowMs);
  Serial.printf_P(PSTR("[ACCESS] PIN ditolak (%u/%u)\n"), guard_.failures(), AppConfig::LOCKOUT_ATTEMPTS);
}

void AccessController::persistGuard() {
  state_.setLockout(guard_.failures(), guard_.until());
  if (!state_.save()) Serial.println(F("[ACCESS] gagal menyimpan state ke flash"));
}

#if ENABLE_DEMO_SHORTCUTS
bool AccessController::runDemoAction(DemoShortcuts::Action action, uint32_t nowMs) {
  using Action = DemoShortcuts::Action;
  switch (action) {
    case Action::None:
      return false;
    case Action::Restart:
      Serial.println(F("[DEMO] 123#: output dimatikan, restart ESP"));
      box_.shutdownOutputs();
      Serial.flush();
      ESP.restart();
      return true;
    case Action::ClearLockout:
      guard_.reset();
      persistGuard();
      display_.flash("LOCKOUT CLEARED", nowMs);
      return true;
    case Action::ReinitLcd:
      display_.begin();
      return true;
    case Action::CoolingTest:
      box_.runCoolingTest();
      display_.flash("COOL TEST 5s", nowMs);
      return true;
  }
  return false;
}
#endif
