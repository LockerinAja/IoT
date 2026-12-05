#include "Cooler.h"

#include "config/AppConfig.h"

CutoffReason Cooler::update(uint32_t nowMs, bool allowed, float temperatureC) {
#if ENABLE_DEMO_SHORTCUTS
  if (testRunning_) return CutoffReason::None;  // tes demo sedang berjalan
#endif
  const CutoffReason tripped = policy_.update(nowMs, allowed, temperatureC);
  if (relay_.isOn() != policy_.isOn()) relay_.set(policy_.isOn());
  return tripped;
}

void Cooler::stop() {
#if ENABLE_DEMO_SHORTCUTS
  testTimer_.detach();
  testRunning_ = false;
#endif
  policy_.stop();
  relay_.set(false);
}

#if ENABLE_DEMO_SHORTCUTS
void Cooler::runTest(uint32_t durationMs) {
  testRunning_ = true;
  relay_.set(true);
  testTimer_.once_ms(durationMs, [this]() {
    relay_.set(false);
    testRunning_ = false;
  });
}
#endif
