#pragma once
// Semua pengaturan firmware yang BUKAN rahasia: pin, waktu, batas memori, pendingin.
// Rahasia (Wi-Fi, broker, ID lokasi/box, sertifikat) ada di include/DeviceConfig.h.
#include <stdint.h>

namespace AppConfig {

// ---------- Versi ----------
constexpr const char* FIRMWARE_VERSION = "1.0.1";

// ---------- Pin NodeMCU (nomor GPIO, bukan label D) ----------
constexpr uint8_t PIN_LOCK_RELAY   = 13;  // D7 -> relay IN3 -> solenoid
constexpr uint8_t PIN_COOLER_RELAY = 16;  // D0 -> relay IN2 -> peltier + fan (+ LED kuning)
constexpr uint8_t PIN_LED_RED      = 2;   // D4, active-LOW: box ada isi
constexpr uint8_t PIN_LED_GREEN    = 0;   // D3, active-LOW: box siap dipakai
constexpr uint8_t PIN_DHT          = 12;  // D6, data DHT22
constexpr uint8_t PIN_SONAR_TRIG   = 15;  // D8, trig HC-SR04
constexpr uint8_t PIN_SONAR_ECHO   = 14;  // D5, echo HC-SR04 lewat pembagi tegangan
constexpr uint8_t PIN_I2C_SDA      = 4;   // D2
constexpr uint8_t PIN_I2C_SCL      = 5;   // D1
// Reed switch pintu memakai A0 (analog), tidak perlu nomor GPIO.

constexpr uint8_t I2C_ADDR_KEYPAD = 0x20;
constexpr uint8_t I2C_ADDR_LCD    = 0x27;

// Relay HW-316 active-LOW. true = saat OFF pin dibuat INPUT (mengambang),
// sehingga aman baik VCC sinyal relay di 3V3 maupun di 5V.
constexpr bool RELAY_OFF_FLOATING = true;

// ---------- Sensor ----------
constexpr uint32_t DHT_INTERVAL_MS    = 2500;  // DHT22 minimal 2 detik
constexpr uint32_t SONAR_INTERVAL_MS  = 250;
constexpr uint32_t SONAR_TIMEOUT_US   = 25000;
constexpr float    OBJECT_PRESENT_BELOW_CM = 15.0f; // jarak <= ini = ada barang
constexpr float    OBJECT_EMPTY_ABOVE_CM   = 18.0f; // jarak >= ini = kosong
constexpr uint8_t  OBJECT_STABLE_READS = 3;    // pembacaan berturut-turut sebelum berubah
constexpr uint32_t OBJECT_FRESH_MS    = 2000;  // pembacaan barang dianggap basi setelah ini
constexpr uint32_t REED_INTERVAL_MS   = 200;   // ADC jangan terlalu sering (ganggu Wi-Fi)
constexpr int      REED_CLOSED_BELOW  = 300;   // A0 < ini = pintu tertutup
constexpr int      REED_OPEN_ABOVE    = 700;   // A0 > ini = pintu terbuka

// ---------- Kunci ----------
constexpr uint32_t UNLOCK_DURATION_MS = 5000;  // sesuai kontrak: buka ±5 detik

// ---------- Pendingin ----------
constexpr float    COOLER_ON_C            = 20.0f; // nyala bila suhu >= ini
constexpr float    COOLER_OFF_C           = 15.0f; // mati bila suhu <= ini
constexpr float    COOLER_MIN_C           = 5.0f;  // cutoff too_cold
constexpr uint32_t COOLER_CHECK_WINDOW_MS = 10UL * 60UL * 1000UL; // cutoff run_too_long bila dalam 10 menit
constexpr float    COOLER_MIN_DROP_C      = 1.0f;  //   suhu turun < 1 C (dan masih di atas COOLER_ON_C)

// ---------- Keypad / PIN ----------
constexpr uint8_t  PIN_LENGTH          = 10;
constexpr uint32_t PIN_INPUT_TIMEOUT_MS = 30000;
constexpr uint8_t  LOCKOUT_ATTEMPTS    = 5;
constexpr uint32_t LOCKOUT_SECONDS     = 180;
constexpr uint32_t KEYPAD_POLL_MS      = 30;

// ---------- Tampilan ----------
constexpr uint32_t LCD_REFRESH_MS   = 500;
constexpr uint32_t LCD_MESSAGE_MS   = 3000;

// ---------- Jaringan ----------
constexpr uint16_t MQTT_RX_BUFFER   = 4096; // config terbesar yang bisa diterima
constexpr uint16_t MQTT_TX_BUFFER   = 512;  // pesan keluar terbesar ±300 byte
constexpr uint16_t TLS_RX_SMALL     = 4096; // dipakai bila broker mendukung MFLN
constexpr uint16_t TLS_RX_FULL      = 16384;
constexpr uint16_t TLS_TX           = 512;
constexpr uint32_t TLS_TIMEOUT_MS   = 15000;
constexpr uint16_t MQTT_KEEPALIVE_S = 30;
constexpr uint32_t RECONNECT_MIN_MS = 1000;
constexpr uint32_t RECONNECT_MAX_MS = 30000;
constexpr uint32_t READING_INTERVAL_MS = 5000;
constexpr uint32_t STATUS_INTERVAL_MS  = 60000;
constexpr uint32_t DIAGNOSTIC_INTERVAL_MS = 10000;

// ---------- Kapasitas penyimpanan (ukuran tetap, tidak tumbuh di RAM) ----------
constexpr uint8_t MAX_PINS          = 12;  // PIN aktif untuk box ini
constexpr uint8_t MAX_USED_PINS     = 8;   // PIN sekali pakai yang sudah terpakai
constexpr uint8_t EVENT_QUEUE_SIZE  = 100; // sesuai kontrak
constexpr uint8_t COMMAND_CACHE_SIZE = 32; // sesuai kontrak
constexpr uint8_t COMMAND_INBOX_SIZE = 4;
constexpr uint8_t PING_INBOX_SIZE    = 2;

}  // namespace AppConfig

// Fitur demo (123#, ###, ***). 0 = tidak ikut di-build.
#ifndef ENABLE_DEMO_SHORTCUTS
#define ENABLE_DEMO_SHORTCUTS 0
#endif
