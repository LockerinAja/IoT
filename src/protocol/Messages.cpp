#include "Messages.h"

#include <ArduinoJson.h>
#include <pgmspace.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

namespace {

// Ubah hasil snprintf menjadi panjang valid, atau 0 bila terpotong/gagal.
size_t finish(int written, size_t capacity) {
  return written > 0 && static_cast<size_t>(written) < capacity ? static_cast<size_t>(written) : 0;
}

// Tulis angka 1 desimal atau "null" bila NAN (sensor gagal).
void numberOrNull(float value, char* out, size_t size) {
  if (isnan(value)) snprintf(out, size, "null");
  else snprintf(out, size, "%.1f", static_cast<double>(value));
}

const char* boolText(bool value) { return value ? "true" : "false"; }

// Nama event sesuai tabel kontrak.
const char* eventName(EventType type) {
  switch (type) {
    case EventType::PinUsed: return "pin_used";
    case EventType::DoorOpened: return "door_opened";
    case EventType::DoorClosed: return "door_closed";
    case EventType::ObjectAppeared: return "object_appeared";
    case EventType::ObjectRemoved: return "object_removed";
    case EventType::ThermalCutoff: return "thermal_cutoff";
    case EventType::KeypadLockout: return "keypad_lockout";
  }
  return "unknown";
}

// Teks error command sesuai kontrak, nullptr untuk sukses.
const char* errorName(CommandError error) {
  switch (error) {
    case CommandError::Expired: return "expired";
    case CommandError::UnknownBox: return "unknown_box";
    case CommandError::Unsupported: return "unsupported";
    case CommandError::HardwareFault: return "hardware_fault";
    case CommandError::None: break;
  }
  return nullptr;
}

// Terjemahkan teks type command. Backend memakai huruf besar, huruf kecil tetap diterima.
CommandType commandTypeFrom(const char* text) {
  struct Entry { const char* name; CommandType type; };
  static const Entry entries[] = {
      {"unlock", CommandType::Unlock},
      {"deactivate", CommandType::Deactivate},
      {"activate", CommandType::Activate},
      {"maintenance_on", CommandType::MaintenanceOn},
      {"maintenance_off", CommandType::MaintenanceOff},
      {"reset", CommandType::Reset},
  };
  if (!text) return CommandType::Unknown;
  for (const Entry& entry : entries)
    if (strcasecmp(text, entry.name) == 0) return entry.type;
  return CommandType::Unknown;
}

// Salin UUID valid ke out. false bila tidak valid.
bool copyUuid(const char* source, char* out) {
  if (!Uuid::isValid(source)) return false;
  memcpy(out, source, Uuid::TEXT_SIZE);
  return true;
}

}  // namespace

namespace Messages {

size_t writeStatus(char* buffer, size_t capacity, int64_t now, const char* firmware) {
  char ts[IsoTime::TEXT_SIZE];
  IsoTime::format(now, ts);
  return finish(snprintf_P(buffer, capacity, PSTR("{\"v\":%d,\"state\":\"online\",\"ts\":\"%s\",\"fw\":\"%s\",\"boxCount\":1}"),
                         VERSION, ts, firmware),
                capacity);
}

const char* offlineStatus() { return "{\"v\":1,\"state\":\"offline\"}"; }

size_t writeReading(char* buffer, size_t capacity, const BoxReading& reading, int64_t now) {
  char ts[IsoTime::TEXT_SIZE], temperature[12], humidity[12];
  IsoTime::format(now, ts);
  numberOrNull(reading.temperatureC, temperature, sizeof(temperature));
  numberOrNull(reading.humidityPct, humidity, sizeof(humidity));
  return finish(snprintf_P(buffer, capacity,
                           PSTR("{\"v\":%d,\"ts\":\"%s\",\"temperatureC\":%s,\"humidityPct\":%s,\"objectPresent\":%s,"
                                "\"doorOpen\":%s,\"locked\":%s,\"coolerOn\":%s}"),
                         VERSION, ts, temperature, humidity, boolText(reading.objectPresent),
                         boolText(reading.doorOpen), boolText(reading.locked), boolText(reading.coolerOn)),
                capacity);
}

size_t writeEvent(char* buffer, size_t capacity, const EventRecord& event) {
  char ts[IsoTime::TEXT_SIZE], data[96], eventId[Uuid::TEXT_SIZE];
  IsoTime::format(event.timestamp, ts);
  Uuid::fromBytes(event.eventId, eventId);
  data[0] = '\0';

  switch (event.type) {
    case EventType::PinUsed: {
      char pinId[Uuid::TEXT_SIZE];
      Uuid::fromBytes(event.pinId, pinId);
      snprintf(data, sizeof(data), ",\"data\":{\"pinId\":\"%s\",\"pinType\":\"%s\"}", pinId,
               event.pinType == PinType::Delivery ? "delivery" : "customer");
      break;
    }
    case EventType::ThermalCutoff:
      snprintf(data, sizeof(data), ",\"data\":{\"reason\":\"%s\"}",
               event.cutoffReason == CutoffReason::TooCold ? "too_cold" : "run_too_long");
      break;
    case EventType::KeypadLockout: {
      char until[IsoTime::TEXT_SIZE];
      IsoTime::format(event.lockoutUntil, until);
      snprintf(data, sizeof(data), ",\"data\":{\"until\":\"%s\",\"failedAttempts\":%u}", until,
               static_cast<unsigned>(event.failedAttempts));
      break;
    }
    default:
      break;
  }

  return finish(snprintf_P(buffer, capacity, PSTR("{\"v\":%d,\"eventId\":\"%s\",\"ts\":\"%s\",\"type\":\"%s\",\"queued\":%s%s}"),
                         VERSION, eventId, ts, eventName(event.type), boolText(event.queued), data),
                capacity);
}

size_t writeCommandResult(char* buffer, size_t capacity, const CommandResult& result) {
  char ts[IsoTime::TEXT_SIZE], error[24];
  IsoTime::format(result.timestamp, ts);
  const char* name = errorName(result.error);
  if (name) snprintf(error, sizeof(error), "\"%s\"", name);
  else snprintf(error, sizeof(error), "null");
  return finish(snprintf_P(buffer, capacity,
                           PSTR("{\"v\":%d,\"commandId\":\"%s\",\"boxId\":\"%s\",\"ok\":%s,\"error\":%s,\"ts\":\"%s\"}"),
                         VERSION, result.commandId, result.boxId, boolText(result.ok), error, ts),
                capacity);
}

size_t writePong(char* buffer, size_t capacity, const char* pingId, int64_t now) {
  char ts[IsoTime::TEXT_SIZE];
  IsoTime::format(now, ts);
  return finish(snprintf_P(buffer, capacity, PSTR("{\"v\":%d,\"pingId\":\"%s\",\"ts\":\"%s\"}"), VERSION, pingId, ts),
                capacity);
}

bool isLocationEvent(EventType type) { return type == EventType::KeypadLockout; }

bool parseCommand(const char* payload, CommandMessage& out) {
  JsonDocument doc;
  if (deserializeJson(doc, payload) || doc["v"].as<int>() != VERSION) return false;
  if (!copyUuid(doc["commandId"] | "", out.commandId) || !copyUuid(doc["boxId"] | "", out.boxId)) return false;
  out.type = commandTypeFrom(doc["type"] | "");
  out.issuedAt = IsoTime::parse(doc["issuedAt"] | "");
  out.expiresAt = IsoTime::parse(doc["expiresAt"] | "");
  return out.issuedAt > 0 && out.expiresAt > out.issuedAt;
}

bool parsePing(const char* payload, char pingId[Uuid::TEXT_SIZE]) {
  JsonDocument doc;
  if (deserializeJson(doc, payload) || doc["v"].as<int>() != VERSION) return false;
  return copyUuid(doc["pingId"] | "", pingId);
}

}  // namespace Messages
