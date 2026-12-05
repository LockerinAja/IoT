// ChillPod smart locker — firmware NodeMCU ESP8266 (satu lokasi, satu box).
// File ini hanya merangkai modul: urutan start di setup() dan siklus kerja di loop().
// Detail setiap bagian ada di folder config/, net/, protocol/, storage/, box/, ui/, app/, demo/.
#include <Arduino.h>
#include <Wire.h>

#include "app/AccessController.h"
#include "app/BoxController.h"
#include "app/CommandHandler.h"
#include "app/Diagnostics.h"
#include "app/EventReporter.h"
#include "app/MessageRouter.h"
#include "app/Telemetry.h"
#include "box/Cooler.h"
#include "box/Indicators.h"
#include "box/Lock.h"
#include "box/Sensors.h"
#include "config/AppConfig.h"
#include "net/MqttLink.h"
#include "net/TimeSync.h"
#include "net/WifiManager.h"
#include "storage/CommandCache.h"
#include "storage/ConfigStore.h"
#include "storage/DeviceState.h"
#include "storage/EventQueue.h"
#include "storage/Storage.h"
#include "ui/Display.h"
#include "ui/Keypad.h"
#include "ui/SerialConsole.h"

using namespace AppConfig;

// ---------- Hardware ----------
static Lock lock(PIN_LOCK_RELAY);
static Cooler cooler(PIN_COOLER_RELAY, CoolingSettings{COOLER_ON_C, COOLER_OFF_C, COOLER_MIN_C, COOLER_CHECK_WINDOW_MS,
                                                       COOLER_MIN_DROP_C});
static Sensors sensors;
static Indicators indicators;
static Display display;
static Keypad keypad;

// ---------- Penyimpanan ----------
static ConfigStore config;
static DeviceState state;
static EventQueue eventQueue;
static CommandCache commandCache;

// ---------- Logika aplikasi ----------
static EventReporter events(eventQueue);
static BoxController box(sensors, lock, cooler, config, events);
static AccessController access(keypad, display, config, state, events, box);
static CommandHandler commands(commandCache, state, box);
static Telemetry telemetry(box);
static MessageRouter router(config, state, box, commands, telemetry);
static SerialConsole console(display);

// Teruskan pesan MQTT ke router (library butuh fungsi biasa, bukan method).
static void onMqttMessage(const char* suffix, const char* payload, size_t length) {
  router.route(suffix, payload, length);
}

// Urutan kontrak saat koneksi baru: status online -> subscribe -> (event dikirim di loop).
static void onBrokerConnected(uint32_t nowMs) {
  telemetry.publishStatus(nowMs);
  const bool subscribed =
      MqttLink::subscribe("command", 1) && MqttLink::subscribe("config", 1) && MqttLink::subscribe("ping", 1);
  Serial.println(subscribed ? F("[MQTT] subscribe OK") : F("[MQTT] subscribe GAGAL"));
}

// Perbarui LED dan LCD dari kondisi terkini.
static void updateUserInterface(uint32_t nowMs) {
  const bool ready = TimeSync::synced() && config.loaded();
  const uint32_t lockout = access.lockoutSeconds();
  indicators.show(box.objectPresent(),
                  ready && state.enabled() && !box.maintenance() && !box.objectPresent() && lockout == 0);

  const DisplayModel model{MqttLink::connected(), ready,           state.enabled(), box.maintenance(),
                           box.doorOpen(),        box.objectPresent(), box.coolerOn(), box.temperatureC(),
                           lockout,               access.input()};
  display.render(model, nowMs);
}

void setup() {
  // 1. Output aman dulu: kunci terkunci, pendingin mati, LED mati.
  lock.begin();
  cooler.begin();
  indicators.begin();

  Serial.begin(115200);
  Serial.println();

  // 2. Perangkat I2C dan sensor.
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(100000);
  const bool lcdOk = display.begin();
  const bool keypadOk = keypad.begin();
  Serial.printf_P(PSTR("[BOOT] LCD %s | keypad %s\n"), lcdOk ? "OK" : "TIDAK ADA", keypadOk ? "OK" : "TIDAK ADA");
  sensors.begin();

  // 3. Data tersimpan: state, cache command, antrean event, config PIN.
  if (Storage::begin()) {
    state.load();
    commandCache.load();
    if (!eventQueue.begin()) Serial.println(F("[BOOT] antrean event tidak tersedia"));
    Serial.printf_P(PSTR("[BOOT] config %s\n"), config.loadFromFlash() ? "dimuat dari flash" : "belum ada");
    router.applyConfigFlags();
  }
  access.begin();

  // 4. Jaringan (berjalan di latar belakang; keypad & pendingin tetap jalan saat offline).
  WifiManager::begin();
  TimeSync::begin();
  MqttLink::begin(onMqttMessage);

  Diagnostics::printBoot();
}

void loop() {
  const uint32_t nowMs = millis();

  // Jaringan & pesan ke/dari backend.
  if (MqttLink::maintain(nowMs, WifiManager::connected() && TimeSync::synced())) onBrokerConnected(nowMs);
  commands.processNext();
  commands.flushPending();
  events.flush();
  telemetry.tick(nowMs);

  // Kontrol lokal (tetap berjalan saat offline).
  box.tick(nowMs);
  access.tick(nowMs);
  updateUserInterface(nowMs);

  console.tick();
  Diagnostics::tick(nowMs, box, access, config, events, sensors);
  delay(1);
}
