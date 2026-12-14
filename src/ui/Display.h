#pragma once
// LCD 16x2 I2C. Layar: siap/idle, ketik PIN, pesan singkat (granted/denied/dll),
// keypad terkunci, dan offline. Baris hanya ditulis ulang bila isinya berubah.
#include <LiquidCrystal_I2C.h>

#include "config/AppConfig.h"

// Ringkasan kondisi yang perlu ditampilkan.
struct DisplayModel {
  bool online;          // terhubung ke broker
  bool ready;           // waktu tersinkron + config ada
  bool enabled;         // box tidak di-deactivate
  bool maintenance;     // ditandai maintenance oleh partner
  bool doorOpen;
  bool objectPresent;
  bool coolerOn;
  float temperatureC;
  uint32_t lockoutSeconds;
  const char* pinInput; // ketikan PIN saat ini ("" bila kosong)
};

class Display {
 public:
  // Inisialisasi LCD (Wire harus sudah di-begin). false bila LCD tidak terdeteksi.
  bool begin();

  // Tampilkan pesan sementara selama LCD_MESSAGE_MS.
  void flash(const char* message, uint32_t nowMs);

  // Hapus pesan sementara (mis. saat mulai mengetik lagi).
  void clearFlash() { message_[0] = '\0'; }

  // Gambar ulang layar sesuai model (dibatasi LCD_REFRESH_MS).
  void render(const DisplayModel& model, uint32_t nowMs);

  bool present() const { return present_; }

 private:
  // Tulis satu baris 16 karakter hanya bila berbeda dari isi sebelumnya.
  void writeRow(uint8_t row, const char* text);

  LiquidCrystal_I2C lcd_{AppConfig::I2C_ADDR_LCD, 16, 2};
  bool present_ = false;
  char rows_[2][17] = {};
  char message_[17] = {};
  uint32_t messageAt_ = 0;
  uint32_t renderedAt_ = 0;
};
