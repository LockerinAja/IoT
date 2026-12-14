#pragma once
// Pesan rutin ke backend: status online (60 detik), reading box (5 detik), dan balasan ping.
#include "BoxController.h"
#include "config/AppConfig.h"
#include "protocol/Uuid.h"

class Telemetry {
 public:
  explicit Telemetry(const BoxController& box) : box_(box) {}

  // Kirim status online (retained). Dipanggil juga tepat setelah connect.
  void publishStatus(uint32_t nowMs);

  // Catat ping yang harus dibalas (dipanggil dari callback MQTT).
  void queuePong(const char pingId[Uuid::TEXT_SIZE]);

  // Kirim pesan yang sudah waktunya. Panggil setiap loop.
  void tick(uint32_t nowMs);

 private:
  // Kirim reading box saat ini (QoS 0, tidak diantrekan bila offline).
  void publishReading();

  // Balas semua ping yang menunggu.
  void publishPongs();

  const BoxController& box_;
  uint32_t statusAt_ = 0;
  uint32_t readingAt_ = 0;
  char pongs_[AppConfig::PING_INBOX_SIZE][Uuid::TEXT_SIZE] = {};
  uint8_t pongCount_ = 0;
};
