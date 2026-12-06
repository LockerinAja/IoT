#include "BoxController.h"

#include <Arduino.h>

#include "config/AppConfig.h"
#include "net/TimeSync.h"

void BoxController::tick(uint32_t nowMs) {
  sensors_.tick(nowMs);
  trackDoor();
  trackObject();
  controlCooling(nowMs);
}

void BoxController::unlock() { lock_.unlockFor(AppConfig::UNLOCK_DURATION_MS); }

void BoxController::reset() {
  lock_.lockNow();
  cooler_.stop();
  cooler_.clearCutoff();
  sensors_.forget();
  doorKnown_ = objectKnown_ = false;  // status dibaca ulang tanpa memicu event palsu
}

void BoxController::applyCoolingConfig(bool cooling, bool changed) {
  if (!changed) return;
  cooler_.clearCutoff();  // flag berubah = permintaan baru dari BE: lepas cutoff pengaman
  if (cooling) cooler_.startCycle();  // ON: langsung dingin sampai batas OFF, tidak menunggu suhu >= batas ON
  else cooler_.stop();                // OFF: langsung mati, tidak menunggu loop berikutnya
  Serial.printf_P(PSTR("[COOL] config BE: cooling %s\n"), cooling ? "ON" : "OFF");
}

void BoxController::shutdownOutputs() {
  lock_.lockNow();
  cooler_.stop();
}

BoxReading BoxController::reading() const {
  return BoxReading{sensors_.temperatureC(), sensors_.humidityPct(), objectPresent_, doorOpen_,
                    lock_.isLocked(),        cooler_.isOn()};
}

void BoxController::trackDoor() {
  if (!sensors_.doorKnown()) return;
  const bool open = sensors_.doorOpen();
  if (!doorKnown_) {  // pembacaan pertama hanya menjadi acuan, bukan event
    doorKnown_ = true;
    doorOpen_ = open;
    return;
  }
  if (open == doorOpen_) return;
  doorOpen_ = open;
  Serial.printf_P(PSTR("[BOX] pintu %s\n"), open ? "TERBUKA" : "TERTUTUP");
  events_.report(open ? EventType::DoorOpened : EventType::DoorClosed);
}

void BoxController::trackObject() {
  if (!sensors_.objectKnown()) return;
  const bool present = sensors_.objectPresent();
  if (!objectKnown_) {
    objectKnown_ = true;
    objectPresent_ = present;
    return;
  }
  if (present == objectPresent_) return;
  objectPresent_ = present;
  Serial.printf_P(PSTR("[BOX] barang %s\n"), present ? "MASUK" : "DIAMBIL");
  events_.report(present ? EventType::ObjectAppeared : EventType::ObjectRemoved);

  if (!present) cooler_.clearCutoff();  // barang diambil: cutoff pengaman selesai
}

void BoxController::controlCooling(uint32_t nowMs) {
  // Syarat dari BE: flag cooling ON dan ada booking berjalan (customer PIN berlaku sekarang).
  const bool requestedByBackend = config_.boxCooling() && config_.hasActiveBooking(TimeSync::now());
  // Syarat lokal: ada barang (pembacaan masih baru) dan pintu tertutup.
  coolingAllowed_ = requestedByBackend && objectKnown_ && objectPresent_ && sensors_.objectFresh(nowMs) &&
                    doorKnown_ && !doorOpen_;

  const CutoffReason tripped = cooler_.update(nowMs, coolingAllowed_, sensors_.temperatureC());
  if (tripped == CutoffReason::None) return;
  Serial.printf_P(PSTR("[COOL] CUTOFF: %s\n"), tripped == CutoffReason::TooCold ? "too_cold" : "run_too_long");
  events_.thermalCutoff(tripped);
}
