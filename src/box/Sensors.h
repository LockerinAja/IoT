#pragma once
// Pembacaan sensor box (hanya membaca, tidak menggerakkan aktuator):
// DHT22 (suhu/kelembapan), reed switch di A0 (pintu), HC-SR04 (ada barang).
#include <DHT.h>

#include "config/AppConfig.h"

class Sensors {
 public:
  // Siapkan pin dan sensor.
  void begin();

  // Baca sensor yang sudah waktunya dibaca. Panggil sesering mungkin dari loop.
  void tick(uint32_t nowMs);

  // Lupakan status pintu & barang; dideteksi ulang dari awal (command reset).
  void forget();

  float temperatureC() const { return temperatureC_; }
  float humidityPct() const { return humidityPct_; }
  float distanceCm() const { return distanceCm_; }
  int reedRaw() const { return reedRaw_; }

  // Status pintu valid setelah pembacaan pertama yang jelas.
  bool doorKnown() const { return doorKnown_; }
  bool doorOpen() const { return doorOpen_; }

  // Status barang valid setelah beberapa pembacaan stabil.
  bool objectKnown() const { return objectKnown_; }
  bool objectPresent() const { return objectPresent_; }

  // true bila pembacaan barang terakhir masih baru (sonar tidak macet).
  bool objectFresh(uint32_t nowMs) const;

 private:
  // Baca DHT22.
  void readClimate();

  // Baca reed switch dengan histeresis.
  void readDoor();

  // Ukur jarak sekali dan perbarui status barang dengan debounce.
  void readObject(uint32_t nowMs);

  DHT dht_{AppConfig::PIN_DHT, DHT22};
  float temperatureC_ = NAN, humidityPct_ = NAN, distanceCm_ = NAN;
  int reedRaw_ = -1;
  bool doorKnown_ = false, doorOpen_ = false;
  bool objectKnown_ = false, objectPresent_ = false, objectCandidate_ = false;
  uint8_t objectVotes_ = 0;
  uint32_t climateAt_ = 0, doorAt_ = 0, sonarAt_ = 0, objectSeenAt_ = 0;
};
