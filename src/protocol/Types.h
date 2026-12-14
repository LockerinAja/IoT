#pragma once
// Tipe data bersama antar modul: command, hasil command, event, reading, PIN.
// Semua berukuran tetap supaya tidak ada alokasi heap yang tumbuh.
#include <stdint.h>

#include "IsoTime.h"
#include "PinHash.h"
#include "Uuid.h"

// ---------- Command dari backend ----------
enum class CommandType : uint8_t { Unknown, Unlock, Deactivate, Activate, MaintenanceOn, MaintenanceOff, Reset };

enum class CommandError : uint8_t { None, Expired, UnknownBox, Unsupported, HardwareFault };

struct CommandMessage {
  char commandId[Uuid::TEXT_SIZE];
  char boxId[Uuid::TEXT_SIZE];
  CommandType type;
  int64_t issuedAt;
  int64_t expiresAt;
};

struct CommandResult {
  char commandId[Uuid::TEXT_SIZE];
  char boxId[Uuid::TEXT_SIZE];
  bool ok;
  CommandError error;
  int64_t timestamp;
};

// ---------- Event ke backend ----------
enum class EventType : uint8_t {
  PinUsed,
  DoorOpened,
  DoorClosed,
  ObjectAppeared,
  ObjectRemoved,
  ThermalCutoff,
  KeypadLockout,  // event lokasi (topic "event"), sisanya event box
};

enum class PinType : uint8_t { Customer, Delivery };

enum class CutoffReason : uint8_t { None, TooCold, RunTooLong };

struct EventRecord {
  uint8_t eventId[16];          // UUID biner (lihat Uuid::toBytes)
  uint8_t pinId[16];            // hanya untuk PinUsed
  int64_t timestamp;
  int64_t lockoutUntil;         // hanya untuk KeypadLockout
  EventType type;
  bool queued;
  PinType pinType;              // hanya untuk PinUsed
  CutoffReason cutoffReason;    // hanya untuk ThermalCutoff
  uint8_t failedAttempts;       // hanya untuk KeypadLockout
};

// ---------- Reading periodik ----------
struct BoxReading {
  float temperatureC;  // NAN bila sensor gagal
  float humidityPct;   // NAN bila sensor gagal
  bool objectPresent;
  bool doorOpen;
  bool locked;
  bool coolerOn;
};

// ---------- PIN dari config ----------
struct PinEntry {
  uint8_t pinId[16];  // UUID biner
  uint8_t salt[PinHash::SALT_BYTES];
  uint8_t hash[PinHash::HASH_BYTES];
  int64_t validFrom;
  int64_t validTo;
  PinType type;
  bool singleUse;
};
