#pragma once
// Termostat pendingin dengan histeresis dan cutoff pengaman. Murni logika (bisa dites di laptop).
//  - ON  bila suhu >= onC, OFF bila suhu <= offC.
//  - startCycle(): permintaan baru (config BE OFF -> ON) langsung menyalakan bila suhu > offC,
//                  tanpa menunggu suhu naik lagi ke onC.
//  - Cutoff too_cold     : suhu <= minC.
//  - Cutoff run_too_long : selama menyala dan suhu masih di atas onC, suhu tidak turun
//                          minimal minDropC dalam satu jendela waktu (pendingin tidak efektif).
//  - Cutoff terkunci sampai clearCutoff() dipanggil.
#include <math.h>
#include <stdint.h>

#include "protocol/Types.h"

struct CoolingSettings {
  float onC;
  float offC;
  float minC;
  uint32_t windowMs;
  float minDropC;
};

class CoolingPolicy {
 public:
  explicit CoolingPolicy(const CoolingSettings& settings) : settings_(settings) {}

  // Hitung keputusan baru. Mengembalikan alasan cutoff bila cutoff BARU saja terjadi.
  CutoffReason update(uint32_t nowMs, bool allowed, float temperatureC) {
    if (cutoff_ != CutoffReason::None || !allowed || isnan(temperatureC)) {
      on_ = false;
      return CutoffReason::None;
    }
    if (temperatureC <= settings_.minC) return trip(CutoffReason::TooCold);

    if (!on_ && (temperatureC >= settings_.onC || (startRequested_ && temperatureC > settings_.offC))) {
      on_ = true;
      startWindow(nowMs, temperatureC);
    } else if (on_ && temperatureC <= settings_.offC) {
      on_ = false;
    }
    startRequested_ = false;  // permintaan hanya berlaku sekali, setelah itu termostat biasa

    if (on_ && nowMs - windowStartMs_ >= settings_.windowMs) {
      const bool noProgress = windowStartC_ - temperatureC < settings_.minDropC;
      if (noProgress && temperatureC > settings_.onC) return trip(CutoffReason::RunTooLong);
      startWindow(nowMs, temperatureC);
    }
    return CutoffReason::None;
  }

  // Lepas cutoff (dipanggil saat booking/config berubah, barang diambil, atau reset).
  void clearCutoff() { cutoff_ = CutoffReason::None; }

  // Minta siklus baru: nyala di update berikutnya bila diizinkan dan suhu masih di atas offC.
  void startCycle() { startRequested_ = true; }

  // Matikan output dan batalkan permintaan siklus, tanpa mengubah status cutoff.
  void stop() {
    on_ = false;
    startRequested_ = false;
  }

  bool isOn() const { return on_; }
  CutoffReason cutoff() const { return cutoff_; }

 private:
  // Kunci cutoff dan matikan output.
  CutoffReason trip(CutoffReason reason) {
    cutoff_ = reason;
    on_ = false;
    return reason;
  }

  // Mulai jendela pengecekan efektivitas baru.
  void startWindow(uint32_t nowMs, float temperatureC) {
    windowStartMs_ = nowMs;
    windowStartC_ = temperatureC;
  }

  CoolingSettings settings_;
  bool on_ = false;
  bool startRequested_ = false;
  CutoffReason cutoff_ = CutoffReason::None;
  uint32_t windowStartMs_ = 0;
  float windowStartC_ = NAN;
};
