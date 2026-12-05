#include "Display.h"

#include <Wire.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

bool Display::begin() {
  Wire.beginTransmission(AppConfig::I2C_ADDR_LCD);
  present_ = Wire.endTransmission() == 0;
  if (!present_) return false;
  lcd_.init();
  lcd_.backlight();
  lcd_.clear();
  rows_[0][0] = rows_[1][0] = '\0';
  writeRow(0, "ChillPod");
  writeRow(1, "Starting...");
  return true;
}

void Display::flash(const char* message, uint32_t nowMs) {
  snprintf(message_, sizeof(message_), "%s", message);
  messageAt_ = nowMs;
  renderedAt_ = 0;  // tampilkan segera
}

void Display::render(const DisplayModel& model, uint32_t nowMs) {
  if (!present_ || nowMs - renderedAt_ < AppConfig::LCD_REFRESH_MS) return;
  renderedAt_ = nowMs;
  char line[24];  // writeRow memotong ke 16 karakter

  if (model.lockoutSeconds) {
    writeRow(0, "KEYPAD LOCKED");
    snprintf(line, sizeof(line), "Retry in %lus", static_cast<unsigned long>(model.lockoutSeconds));
    writeRow(1, line);
    return;
  }
  if (message_[0] && nowMs - messageAt_ < AppConfig::LCD_MESSAGE_MS) {
    writeRow(0, message_);
    writeRow(1, "");
    return;
  }
  message_[0] = '\0';

  if (model.pinInput[0]) {
    writeRow(0, "PIN #=OK *=DEL");
    writeRow(1, model.pinInput);
    return;
  }

  // Layar idle: baris 1 jaringan + suhu, baris 2 status box.
  char temperature[8];
  if (isnan(model.temperatureC)) snprintf(temperature, sizeof(temperature), "--");
  else snprintf(temperature, sizeof(temperature), "%.1f", static_cast<double>(model.temperatureC));
  snprintf(line, sizeof(line), "%s T:%sC", model.online ? "ONLINE " : "OFFLINE", temperature);
  writeRow(0, line);

  if (!model.ready) writeRow(1, "WAIT TIME/CONFIG");
  else if (model.maintenance) writeRow(1, "MAINTENANCE");
  else if (!model.enabled) writeRow(1, "DISABLED");
  else {
    snprintf(line, sizeof(line), "%s %s %s", model.doorOpen ? "OPEN" : "SHUT", model.objectPresent ? "FULL " : "EMPTY",
             model.coolerOn ? "COOL" : "");
    writeRow(1, line);
  }
}

void Display::writeRow(uint8_t row, const char* text) {
  char padded[17];
  snprintf(padded, sizeof(padded), "%-16s", text);
  if (strcmp(padded, rows_[row]) == 0) return;
  memcpy(rows_[row], padded, sizeof(padded));
  lcd_.setCursor(0, row);
  lcd_.print(padded);
}
