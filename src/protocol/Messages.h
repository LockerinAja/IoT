#pragma once
// Format pesan MQTT sesuai MQTT.md (kontrak v1).
// Penulisan memakai snprintf ke buffer tetap (tanpa heap); pembacaan memakai ArduinoJson.
#include <stddef.h>

#include "Types.h"

namespace Messages {

constexpr int VERSION = 1;

// ---------- Device -> backend. Semua mengembalikan panjang, 0 bila buffer kurang. ----------

// Payload status online (retained).
size_t writeStatus(char* buffer, size_t capacity, int64_t now, const char* firmware);

// Payload LWT offline (tanpa timestamp, sesuai kontrak).
const char* offlineStatus();

// Payload reading periodik satu box.
size_t writeReading(char* buffer, size_t capacity, const BoxReading& reading, int64_t now);

// Payload event box atau event lokasi.
size_t writeEvent(char* buffer, size_t capacity, const EventRecord& event);

// Payload hasil command.
size_t writeCommandResult(char* buffer, size_t capacity, const CommandResult& result);

// Payload balasan ping.
size_t writePong(char* buffer, size_t capacity, const char* pingId, int64_t now);

// true bila event dikirim ke topic lokasi ("event"), false bila ke "box/{boxId}/event".
bool isLocationEvent(EventType type);

// ---------- Backend -> device ----------

// Parse command. false bila JSON rusak, v != 1, atau field wajib tidak valid (dibuang tanpa balasan).
bool parseCommand(const char* payload, CommandMessage& out);

// Parse ping dan ambil pingId. false bila tidak valid.
bool parsePing(const char* payload, char pingId[Uuid::TEXT_SIZE]);

}  // namespace Messages
