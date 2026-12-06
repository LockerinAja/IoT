#pragma once
// Logika satu box: membaca sensor, melaporkan perubahan pintu/barang,
// mengatur pendingin sesuai aturan booking, dan menjalankan aksi kunci/reset.
#include "EventReporter.h"
#include "box/Cooler.h"
#include "box/Lock.h"
#include "box/Sensors.h"
#include "storage/ConfigStore.h"

class BoxController {
 public:
  BoxController(Sensors& sensors, Lock& lock, Cooler& cooler, const ConfigStore& config, EventReporter& events)
      : sensors_(sensors), lock_(lock), cooler_(cooler), config_(config), events_(events) {}

  // Baca sensor, kirim event perubahan, dan jalankan termostat. Panggil setiap loop.
  void tick(uint32_t nowMs);

  // Buka kunci ±5 detik (PIN benar atau command unlock).
  void unlock();

  // Command reset: kunci, lupakan status pintu/barang, lanjutkan kontrol normal.
  void reset();

  // Terapkan flag cooling dari config BE (satu-satunya saklar cooler dari aplikasi).
  // OFF -> cooler dimatikan sekarang.
  // ON  -> siklus baru: nyala sampai suhu <= batas OFF (bila ada barang & pintu tertutup), lalu termostat biasa.
  // Bila flag berubah, cutoff pengaman dilepas.
  void applyCoolingConfig(bool cooling, bool changed);

  // Matikan semua aktuator (sebelum restart).
  void shutdownOutputs();

  void setMaintenance(bool on) { maintenance_ = on; }
  bool maintenance() const { return maintenance_; }

  // Isi reading untuk dikirim ke backend.
  BoxReading reading() const;

  bool doorOpen() const { return doorOpen_; }
  bool objectPresent() const { return objectPresent_; }
  bool locked() const { return lock_.isLocked(); }
  bool coolerOn() const { return cooler_.isOn(); }
  bool coolingAllowed() const { return coolingAllowed_; }
  CutoffReason cutoff() const { return cooler_.cutoff(); }
  float temperatureC() const { return sensors_.temperatureC(); }

#if ENABLE_DEMO_SHORTCUTS
  // Demo: nyalakan pendingin 5 detik tanpa syarat.
  void runCoolingTest() { cooler_.runTest(5000); }
#endif

 private:
  // Bandingkan status pintu terbaru dengan yang terakhir dilaporkan.
  void trackDoor();

  // Bandingkan status barang terbaru dengan yang terakhir dilaporkan.
  void trackObject();

  // Hitung syarat pendingin lalu jalankan termostat.
  void controlCooling(uint32_t nowMs);

  Sensors& sensors_;
  Lock& lock_;
  Cooler& cooler_;
  const ConfigStore& config_;
  EventReporter& events_;

  bool doorKnown_ = false, doorOpen_ = false;
  bool objectKnown_ = false, objectPresent_ = false;
  bool coolingAllowed_ = false;
  bool maintenance_ = false;
};
