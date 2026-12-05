#include "Diagnostics.h"

#include <Arduino.h>

#include "config/AppConfig.h"
#include "net/MqttLink.h"
#include "net/TimeSync.h"
#include "net/WifiManager.h"

namespace {

uint32_t printedAt = 0;

const char* cutoffName(CutoffReason reason) {
  switch (reason) {
    case CutoffReason::TooCold: return "too_cold";
    case CutoffReason::RunTooLong: return "run_too_long";
    case CutoffReason::None: break;
  }
  return "-";
}

}  // namespace

namespace Diagnostics {

void printBoot() {
  Serial.printf_P(PSTR("[BOOT] ChillPod firmware %s\n"), AppConfig::FIRMWARE_VERSION);
  Serial.printf_P(PSTR("[BOOT] reset: %s\n"), ESP.getResetInfo().c_str());
  Serial.printf_P(PSTR("[BOOT] heap=%u blokTerbesar=%u\n"), ESP.getFreeHeap(), ESP.getMaxFreeBlockSize());
}

void tick(uint32_t nowMs, const BoxController& box, const AccessController& access, const ConfigStore& config,
          const EventReporter& events, const Sensors& sensors) {
  if (nowMs - printedAt < AppConfig::DIAGNOSTIC_INTERVAL_MS) return;
  printedAt = nowMs;

  Serial.printf_P(PSTR("[STATUS] wifi=%s time=%s mqtt=%s config=%s pin=%u antreanEvent=%u | heap=%u blok=%u frag=%u%%\n"),
                  WifiManager::connected() ? "OK" : "--", TimeSync::synced() ? "OK" : "--",
                  MqttLink::connected() ? "ONLINE" : "OFFLINE", config.loaded() ? "OK" : "--", config.pinCount(),
                  events.pending(), ESP.getFreeHeap(), ESP.getMaxFreeBlockSize(), ESP.getHeapFragmentation());

  Serial.printf_P(PSTR("[SENSOR] suhu=%.1fC lembap=%.1f%% reed=%d pintu=%s jarak=%.1fcm barang=%s\n"),
                  sensors.temperatureC(), sensors.humidityPct(), sensors.reedRaw(),
                  !sensors.doorKnown() ? "?" : sensors.doorOpen() ? "BUKA" : "TUTUP", sensors.distanceCm(),
                  !sensors.objectKnown() ? "?" : sensors.objectPresent() ? "ADA" : "KOSONG");

  Serial.printf_P(PSTR("[COOL] izin=%d flagBE=%d booking=%d output=%s cutoff=%s | kunci=%s lockout=%us\n"),
                  box.coolingAllowed(), config.boxCooling(), config.hasActiveBooking(TimeSync::now()),
                  box.coolerOn() ? "ON" : "OFF", cutoffName(box.cutoff()),
                  box.locked() ? "TERKUNCI" : "TERBUKA", access.lockoutSeconds());
}

}  // namespace Diagnostics
