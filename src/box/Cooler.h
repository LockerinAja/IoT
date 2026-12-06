#pragma once
// Pendingin (peltier + fan di satu relay). Menggabungkan CoolingPolicy dengan relay fisik.
#include <Ticker.h>

#include "CoolingPolicy.h"
#include "config/AppConfig.h"
#include "Relay.h"

class Cooler {
 public:
  Cooler(uint8_t pin, const CoolingSettings& settings) : relay_(pin), policy_(settings) {}

  // Pendingin OFF saat start.
  void begin() { relay_.begin(); }

  // Jalankan termostat. allowed = semua syarat booking/barang/pintu terpenuhi.
  // Mengembalikan alasan cutoff bila cutoff baru terjadi (untuk dikirim sebagai event).
  CutoffReason update(uint32_t nowMs, bool allowed, float temperatureC);

  // Matikan sekarang (config cooling OFF / reset / sebelum restart).
  void stop();

  // Lepas cutoff yang terkunci.
  void clearCutoff() { policy_.clearCutoff(); }

  // Mulai siklus baru: nyala bila diizinkan dan suhu masih di atas batas OFF.
  void startCycle() { policy_.startCycle(); }

  bool isOn() const { return relay_.isOn(); }
  CutoffReason cutoff() const { return policy_.cutoff(); }

#if ENABLE_DEMO_SHORTCUTS
  // Demo: nyalakan paksa selama durationMs, mengabaikan termostat.
  void runTest(uint32_t durationMs);
#endif

 private:
  Relay relay_;
  CoolingPolicy policy_;
#if ENABLE_DEMO_SHORTCUTS
  Ticker testTimer_;
  volatile bool testRunning_ = false;
#endif
};
