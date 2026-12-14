#include "EventReporter.h"

#include <Arduino.h>
#include <string.h>

#include "config/AppConfig.h"
#include "config/Secrets.h"
#include "net/MqttLink.h"
#include "net/TimeSync.h"
#include "protocol/Messages.h"

bool EventReporter::report(EventType type) {
  EventRecord event;
  return prepare(event, type) && enqueue(event);
}

bool EventReporter::pinUsed(const uint8_t pinId[16], PinType pinType) {
  EventRecord event;
  if (!prepare(event, EventType::PinUsed)) return false;
  memcpy(event.pinId, pinId, sizeof(event.pinId));
  event.pinType = pinType;
  return enqueue(event);
}

bool EventReporter::thermalCutoff(CutoffReason reason) {
  EventRecord event;
  if (!prepare(event, EventType::ThermalCutoff)) return false;
  event.cutoffReason = reason;
  return enqueue(event);
}

bool EventReporter::keypadLockout(int64_t until, uint8_t failedAttempts) {
  EventRecord event;
  if (!prepare(event, EventType::KeypadLockout)) return false;
  event.lockoutUntil = until;
  event.failedAttempts = failedAttempts;
  return enqueue(event);
}

void EventReporter::flush() {
  EventRecord event;
  if (!MqttLink::connected() || !queue_.peek(event)) return;

  char payload[AppConfig::MQTT_TX_BUFFER - 128];
  const size_t length = Messages::writeEvent(payload, sizeof(payload), event);
  if (length == 0) {
    queue_.pop();  // tidak mungkin dikirim; jangan sampai memblokir antrean
    return;
  }

  char suffix[64];
  if (Messages::isLocationEvent(event.type)) snprintf(suffix, sizeof(suffix), "event");
  else snprintf(suffix, sizeof(suffix), "box/%s/event", BOX_ID);

  // QoS 1: publish menunggu PUBACK. Dibuang dari antrean hanya bila sukses.
  if (MqttLink::publish(suffix, payload, length, false, 1)) queue_.pop();
}

bool EventReporter::prepare(EventRecord& event, EventType type) {
  const int64_t now = TimeSync::now();
  if (now == 0) return false;  // kontrak: tidak ada pesan sebelum NTP tersinkron
  event = EventRecord{};
  uint8_t random[16];
  ESP.random(random, sizeof(random));
  char text[Uuid::TEXT_SIZE];
  Uuid::fromRandomBytes(random, text);
  Uuid::toBytes(text, event.eventId);
  event.timestamp = now;
  event.type = type;
  event.queued = !MqttLink::connected();
  return true;
}

bool EventReporter::enqueue(const EventRecord& event) {
  const bool ok = queue_.push(event);
  if (!ok) Serial.println(F("[EVENT] gagal menyimpan event ke flash"));
  return ok;
}
