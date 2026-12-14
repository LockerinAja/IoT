#pragma once
// Membuat event (MQTT.md 4.3 & 4.4), menyimpannya di antrean flash,
// lalu mengirimnya berurutan saat terhubung ke broker.
#include "protocol/Types.h"
#include "storage/EventQueue.h"

class EventReporter {
 public:
  explicit EventReporter(EventQueue& queue) : queue_(queue) {}

  // Event tanpa data: pintu dibuka/ditutup, barang muncul/diambil.
  bool report(EventType type);

  // PIN dari daftar tersimpan diterima di keypad.
  bool pinUsed(const uint8_t pinId[16], PinType pinType);

  // Pendingin dimatikan pengaman.
  bool thermalCutoff(CutoffReason reason);

  // Keypad terkunci karena terlalu banyak PIN salah (event lokasi).
  bool keypadLockout(int64_t until, uint8_t failedAttempts);

  // Kirim satu event terdepan bila tersambung. Panggil setiap loop.
  void flush();

  uint8_t pending() const { return queue_.size(); }

 private:
  // Isi field umum (id, waktu, queued). false bila jam belum tersinkron.
  bool prepare(EventRecord& event, EventType type);

  // Simpan event ke antrean flash.
  bool enqueue(const EventRecord& event);

  EventQueue& queue_;
};
