// Tes logika murni firmware di laptop (tanpa board). Jalankan: python test/run_host_tests.py
// Mencakup: waktu ISO, UUID, hash PIN (test vector MQTT.md), format/parse pesan,
// termostat + cutoff, lockout keypad, input PIN, dan shortcut demo.
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "box/CoolingPolicy.h"
#include "demo/DemoShortcuts.h"
#include "protocol/IsoTime.h"
#include "protocol/Messages.h"
#include "protocol/PinHash.h"
#include "protocol/Uuid.h"
#include "ui/PinGuard.h"
#include "ui/PinInput.h"

static int failures = 0;
static int checks = 0;

// Catat satu pemeriksaan; cetak lokasi bila gagal.
#define CHECK(condition)                                                     \
  do {                                                                       \
    ++checks;                                                                \
    if (!(condition)) {                                                      \
      ++failures;                                                            \
      printf("GAGAL %s:%d  %s\n", __FILE__, __LINE__, #condition);           \
    }                                                                        \
  } while (0)

// Waktu ISO 8601 UTC: parse, format, dan penolakan format salah.
static void testIsoTime() {
  CHECK(IsoTime::parse("2026-10-24T09:15:30Z") == 1792833330);
  CHECK(IsoTime::parse("2026-10-24T09:15:30.123456Z") == 1792833330);
  CHECK(IsoTime::parse("2028-02-29T00:00:00Z") > 0);  // kabisat
  CHECK(IsoTime::parse("2026-02-29T00:00:00Z") == 0);  // bukan kabisat
  CHECK(IsoTime::parse("2026-10-24 09:15:30Z") == 0);
  CHECK(IsoTime::parse("2026-10-24T09:15:30") == 0);
  CHECK(IsoTime::parse(nullptr) == 0);
  char text[IsoTime::TEXT_SIZE];
  IsoTime::format(1792833330, text);
  CHECK(strcmp(text, "2026-10-24T09:15:30Z") == 0);
  IsoTime::format(IsoTime::parse("2028-12-31T23:59:59Z"), text);
  CHECK(strcmp(text, "2028-12-31T23:59:59Z") == 0);
}

// UUID: validasi dan konversi teks <-> biner bolak-balik.
static void testUuid() {
  const char* id = "0f1e2d3c-4b5a-4968-8776-655443322110";
  CHECK(Uuid::isValid(id));
  CHECK(!Uuid::isValid("0f1e2d3c4b5a-4968-8776-655443322110x"));
  CHECK(!Uuid::isValid("0f1e2d3c-4b5a-4968-8776-65544332211"));
  uint8_t bytes[16];
  char back[Uuid::TEXT_SIZE];
  CHECK(Uuid::toBytes(id, bytes));
  Uuid::fromBytes(bytes, back);
  CHECK(strcmp(id, back) == 0);
  const uint8_t random[16] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
                              0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
  Uuid::fromRandomBytes(random, back);
  CHECK(Uuid::isValid(back) && back[14] == '4');
}

// Hash PIN sesuai test vector MQTT.md bagian 6.
static void testPinHash() {
  uint8_t salt[16], expected[32], digest[32];
  CHECK(PinHash::decodeHex("00112233445566778899aabbccddeeff", salt, sizeof(salt)));
  CHECK(PinHash::decodeHex("2b3543da626c52601983489d382c0d4c2490312802a20101a2b01459d663732b", expected,
                           sizeof(expected)));
  PinHash::compute(salt, "01234567AB", 10, digest);
  CHECK(PinHash::equals(digest, expected));
  PinHash::compute(salt, "01234567AC", 10, digest);
  CHECK(!PinHash::equals(digest, expected));
  CHECK(!PinHash::decodeHex("00112233445566778899AABBCCDDEEFF", salt, sizeof(salt)));  // harus huruf kecil
  CHECK(!PinHash::decodeHex("0011", salt, sizeof(salt)));
}

// Format pesan keluar dan parse pesan masuk sesuai kontrak.
static void testMessages() {
  char buffer[320];
  const int64_t now = IsoTime::parse("2026-10-24T09:15:35Z");

  BoxReading reading{4.8f, NAN, true, false, true, true};
  CHECK(Messages::writeReading(buffer, sizeof(buffer), reading, now) > 0);
  CHECK(strcmp(buffer,
               "{\"v\":1,\"ts\":\"2026-10-24T09:15:35Z\",\"temperatureC\":4.8,\"humidityPct\":null,"
               "\"objectPresent\":true,\"doorOpen\":false,\"locked\":true,\"coolerOn\":true}") == 0);

  EventRecord event{};
  Uuid::toBytes("b7d0a1c2-3e4f-4a5b-8c6d-7e8f9a0b1c2d", event.eventId);
  Uuid::toBytes("0f1e2d3c-4b5a-4968-8776-655443322110", event.pinId);
  event.timestamp = now;
  event.type = EventType::PinUsed;
  event.pinType = PinType::Delivery;
  CHECK(Messages::writeEvent(buffer, sizeof(buffer), event) > 0);
  CHECK(strcmp(buffer,
               "{\"v\":1,\"eventId\":\"b7d0a1c2-3e4f-4a5b-8c6d-7e8f9a0b1c2d\",\"ts\":\"2026-10-24T09:15:35Z\","
               "\"type\":\"pin_used\",\"queued\":false,\"data\":{\"pinId\":\"0f1e2d3c-4b5a-4968-8776-655443322110\","
               "\"pinType\":\"delivery\"}}") == 0);

  event.type = EventType::KeypadLockout;
  event.queued = true;
  event.lockoutUntil = now + 180;
  event.failedAttempts = 5;
  CHECK(Messages::writeEvent(buffer, sizeof(buffer), event) > 0);
  CHECK(strstr(buffer, "\"data\":{\"until\":\"2026-10-24T09:18:35Z\",\"failedAttempts\":5}") != nullptr);
  CHECK(Messages::isLocationEvent(EventType::KeypadLockout) && !Messages::isLocationEvent(EventType::DoorOpened));

  event.type = EventType::ThermalCutoff;
  event.cutoffReason = CutoffReason::RunTooLong;
  CHECK(Messages::writeEvent(buffer, sizeof(buffer), event) > 0);
  CHECK(strstr(buffer, "\"type\":\"thermal_cutoff\"") && strstr(buffer, "\"reason\":\"run_too_long\""));

  CommandResult result{"6c1d2e3f-4a5b-4c6d-8e7f-90a1b2c3d4e5", "2b3c4d5e-6f70-4812-93a4-b5c6d7e8f901", false,
                       CommandError::Expired, now};
  CHECK(Messages::writeCommandResult(buffer, sizeof(buffer), result) > 0);
  CHECK(strstr(buffer, "\"ok\":false,\"error\":\"expired\"") != nullptr);
  result.ok = true;
  result.error = CommandError::None;
  Messages::writeCommandResult(buffer, sizeof(buffer), result);
  CHECK(strstr(buffer, "\"ok\":true,\"error\":null") != nullptr);

  CHECK(Messages::writeStatus(buffer, 10, now, "1.0.0") == 0);  // buffer terlalu kecil -> 0, bukan JSON terpotong

  CommandMessage command;
  CHECK(Messages::parseCommand(
      "{\"v\":1,\"commandId\":\"6c1d2e3f-4a5b-4c6d-8e7f-90a1b2c3d4e5\",\"boxId\":\"2b3c4d5e-6f70-4812-93a4-b5c6d7e8f901\","
      "\"type\":\"UNLOCK\",\"issuedAt\":\"2026-10-24T09:16:59Z\",\"expiresAt\":\"2026-10-24T09:17:09Z\"}",
      command));
  CHECK(command.type == CommandType::Unlock && command.expiresAt - command.issuedAt == 10);
  CHECK(!Messages::parseCommand("{\"v\":2,\"commandId\":\"6c1d2e3f-4a5b-4c6d-8e7f-90a1b2c3d4e5\"}", command));
  CHECK(!Messages::parseCommand("bukan json", command));
  CHECK(Messages::parseCommand(  // cooler_off sudah tidak dipakai: dibalas unsupported
      "{\"v\":1,\"commandId\":\"6c1d2e3f-4a5b-4c6d-8e7f-90a1b2c3d4e5\",\"boxId\":\"2b3c4d5e-6f70-4812-93a4-b5c6d7e8f901\","
      "\"type\":\"cooler_off\",\"issuedAt\":\"2026-10-24T09:16:59Z\",\"expiresAt\":\"2026-10-24T09:17:09Z\"}",
      command));
  CHECK(command.type == CommandType::Unknown);

  char pingId[Uuid::TEXT_SIZE];
  CHECK(Messages::parsePing("{\"v\":1,\"pingId\":\"9a8b7c6d-5e4f-4321-a0b9-c8d7e6f5a4b3\"}", pingId));
  CHECK(strcmp(pingId, "9a8b7c6d-5e4f-4321-a0b9-c8d7e6f5a4b3") == 0);
}

// Termostat 20/15 C dan cutoff too_cold / run_too_long.
static void testCoolingPolicy() {
  const CoolingSettings settings{20.0f, 15.0f, 5.0f, 600000, 1.0f};
  CoolingPolicy policy(settings);

  CHECK(policy.update(0, true, 19.9f) == CutoffReason::None && !policy.isOn());  // di bawah ON
  policy.update(1000, true, 20.0f);
  CHECK(policy.isOn());
  policy.update(2000, true, 17.0f);
  CHECK(policy.isOn());  // histeresis: tetap ON sampai 15
  policy.update(3000, true, 15.0f);
  CHECK(!policy.isOn());
  policy.update(4000, false, 25.0f);
  CHECK(!policy.isOn());  // tidak diizinkan (mis. pintu terbuka)
  policy.update(5000, true, NAN);
  CHECK(!policy.isOn());  // sensor gagal

  // Tidak efektif: 10 menit hanya turun 0.5 C dan masih di atas 20 C -> cutoff run_too_long.
  CoolingPolicy stuck(settings);
  stuck.update(0, true, 27.0f);
  CHECK(stuck.update(599999, true, 26.5f) == CutoffReason::None);
  CHECK(stuck.update(600000, true, 26.5f) == CutoffReason::RunTooLong);
  CHECK(!stuck.isOn() && stuck.cutoff() == CutoffReason::RunTooLong);
  CHECK(stuck.update(700000, true, 30.0f) == CutoffReason::None && !stuck.isOn());  // terkunci
  stuck.clearCutoff();
  stuck.update(800000, true, 30.0f);
  CHECK(stuck.isOn());  // lepas setelah clearCutoff

  // Efektif: turun >= 1 C per jendela -> tidak cutoff.
  CoolingPolicy working(settings);
  working.update(0, true, 27.0f);
  CHECK(working.update(600000, true, 25.5f) == CutoffReason::None && working.isOn());
  CHECK(working.update(1200000, true, 24.0f) == CutoffReason::None && working.isOn());

  // Sudah di bawah 20 C tapi tertahan di 16 C: tetap jalan, bukan cutoff.
  CoolingPolicy plateau(settings);
  plateau.update(0, true, 21.0f);
  plateau.update(600000, true, 16.5f);
  CHECK(plateau.update(1200000, true, 16.4f) == CutoffReason::None && plateau.isOn());

  // Config ON -> OFF -> ON saat suhu 19 C (di antara 15 dan 20): harus langsung nyala lagi.
  CoolingPolicy toggled(settings);
  toggled.update(0, true, 26.0f);
  toggled.update(300000, true, 19.0f);
  toggled.stop();  // config OFF
  CHECK(!toggled.isOn());
  toggled.startCycle();  // config ON
  toggled.update(310000, true, 19.2f);
  CHECK(toggled.isOn());
  toggled.update(320000, true, 15.0f);
  CHECK(!toggled.isOn());  // sampai batas OFF
  toggled.update(330000, true, 18.0f);
  CHECK(!toggled.isOn());  // setelah itu termostat biasa (tunggu >= 20)

  // Permintaan siklus saat pintu terbuka: ditahan sampai diizinkan.
  CoolingPolicy waiting(settings);
  waiting.startCycle();
  waiting.update(0, false, 18.0f);
  CHECK(!waiting.isOn());
  waiting.update(1000, true, 18.0f);
  CHECK(waiting.isOn());

  // Permintaan siklus saat suhu sudah <= 15: tidak nyala.
  CoolingPolicy alreadyCold(settings);
  alreadyCold.startCycle();
  alreadyCold.update(0, true, 14.0f);
  CHECK(!alreadyCold.isOn());

  // Terlalu dingin.
  CoolingPolicy cold(settings);
  CHECK(cold.update(0, true, 5.0f) == CutoffReason::TooCold && !cold.isOn());

  // millis() wrap tidak memicu cutoff palsu.
  CoolingPolicy wrap(settings);
  wrap.update(0xFFFFFF00u, true, 27.0f);
  CHECK(wrap.update(0x00000100u, true, 26.9f) == CutoffReason::None && wrap.isOn());
}

// Lockout keypad: 5 kali salah -> 180 detik, pulih setelah reboot, reset saat PIN benar.
static void testPinGuard() {
  PinGuard guard(5, 180);
  const int64_t now = 1792833330;
  for (int i = 0; i < 4; ++i) CHECK(!guard.reject(now));
  CHECK(guard.reject(now));  // percobaan ke-5 memicu lockout
  CHECK(guard.blocked(now + 179) && !guard.blocked(now + 180));
  CHECK(guard.remaining(now + 30) == 150);
  CHECK(!guard.reject(now + 10));  // saat terkunci tidak dihitung lagi
  CHECK(guard.expire(now + 180) && guard.failures() == 0);

  PinGuard restored(5, 180);
  restored.restore(5, now + 100);
  CHECK(restored.blocked(now));
  restored.restore(9, now);  // data tidak masuk akal diabaikan
  CHECK(restored.failures() == 5);

  CHECK(!guard.reject(0));  // jam belum sinkron: tidak dihitung
  guard.reject(now);
  guard.reset();
  CHECK(guard.failures() == 0);
}

// Input PIN: maksimal 10 karakter, '*' hapus satu, '#' kirim, timeout 30 detik.
static void testPinInput() {
  PinInput input;
  for (const char* key = "0123456789AB"; *key; ++key) input.press(*key, 0);
  CHECK(strcmp(input.text(), "0123456789") == 0);
  input.press('*', 0);
  CHECK(strcmp(input.text(), "012345678") == 0);
  CHECK(input.press('#', 0));
  input.expire(29999, 30000);
  CHECK(input.length() == 9);
  input.expire(30000, 30000);
  CHECK(input.length() == 0);
  input.press('*', 0);  // backspace saat kosong aman
  CHECK(input.length() == 0);
}

// Shortcut demo: 123#, ### (lockout / LCD), *** (tes pendingin).
static void testDemoShortcuts() {
  using Action = DemoShortcuts::Action;
  DemoShortcuts demo;
  CHECK(demo.onKey('#', "123", false, 0) == Action::Restart);
  CHECK(demo.onKey('#', "9123", false, 0) == Action::None);
  CHECK(demo.onKey('#', "", true, 0) == Action::None);
  CHECK(demo.onKey('#', "", true, 500) == Action::None);
  CHECK(demo.onKey('#', "", true, 1000) == Action::ClearLockout);
  CHECK(demo.onKey('#', "", false, 2000) == Action::None);
  CHECK(demo.onKey('#', "", false, 2100) == Action::None);
  CHECK(demo.onKey('#', "", false, 2200) == Action::ReinitLcd);
  CHECK(demo.onKey('*', "", false, 3000) == Action::None);
  CHECK(demo.onKey('*', "", false, 6000) == Action::None);  // jeda > 2 detik: hitungan ulang
  CHECK(demo.onKey('*', "", false, 6100) == Action::None);
  CHECK(demo.onKey('*', "", false, 6200) == Action::CoolingTest);
}

int main() {
  testIsoTime();
  testUuid();
  testPinHash();
  testMessages();
  testCoolingPolicy();
  testPinGuard();
  testPinInput();
  testDemoShortcuts();
  printf("%d pemeriksaan, %d gagal\n", checks, failures);
  return failures ? 1 : 0;
}
