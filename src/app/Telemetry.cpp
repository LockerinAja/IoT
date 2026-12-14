#include "Telemetry.h"

#include <Arduino.h>
#include <string.h>

#include "config/Secrets.h"
#include "net/MqttLink.h"
#include "net/TimeSync.h"
#include "protocol/Messages.h"

void Telemetry::publishStatus(uint32_t nowMs) {
  statusAt_ = nowMs;
  char payload[160];
  const size_t length = Messages::writeStatus(payload, sizeof(payload), TimeSync::now(), AppConfig::FIRMWARE_VERSION);
  if (length && !MqttLink::publish("status", payload, length, true, 1))
    Serial.println(F("[PUB] status gagal terkirim"));
}

void Telemetry::queuePong(const char pingId[Uuid::TEXT_SIZE]) {
  if (pongCount_ == AppConfig::PING_INBOX_SIZE) return;  // ping berikutnya datang 30 detik lagi
  memcpy(pongs_[pongCount_++], pingId, Uuid::TEXT_SIZE);
}

void Telemetry::tick(uint32_t nowMs) {
  if (!MqttLink::connected()) {
    pongCount_ = 0;  // ping lama tidak berguna setelah koneksi putus
    return;
  }
  publishPongs();
  if (nowMs - readingAt_ >= AppConfig::READING_INTERVAL_MS) {
    readingAt_ = nowMs;
    publishReading();
  }
  if (nowMs - statusAt_ >= AppConfig::STATUS_INTERVAL_MS) publishStatus(nowMs);
}

void Telemetry::publishReading() {
  char payload[224], suffix[64];
  const size_t length = Messages::writeReading(payload, sizeof(payload), box_.reading(), TimeSync::now());
  snprintf(suffix, sizeof(suffix), "box/%s/reading", BOX_ID);
  if (length && !MqttLink::publish(suffix, payload, length, false, 0))
    Serial.println(F("[PUB] reading gagal terkirim"));
}

void Telemetry::publishPongs() {
  char payload[128];
  for (uint8_t i = 0; i < pongCount_; ++i) {
    const size_t length = Messages::writePong(payload, sizeof(payload), pongs_[i], TimeSync::now());
    if (length) MqttLink::publish("pong", payload, length, false, 1);
  }
  pongCount_ = 0;
}
