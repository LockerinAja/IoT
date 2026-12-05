#include "IsoTime.h"

#include <stdio.h>
#include <string.h>

namespace {

const int DAYS_IN_MONTH[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

// Tahun kabisat kalender Gregorian.
bool isLeap(int year) {
  return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

// Baca angka desimal sepanjang width; false bila ada karakter bukan digit.
bool readNumber(const char* text, int width, int& out) {
  out = 0;
  for (int i = 0; i < width; ++i) {
    if (text[i] < '0' || text[i] > '9') return false;
    out = out * 10 + (text[i] - '0');
  }
  return true;
}

// Jumlah hari sejak 1970-01-01 untuk tanggal yang sudah tervalidasi.
int64_t daysSinceEpoch(int year, int month, int day) {
  int64_t days = 0;
  for (int y = 1970; y < year; ++y) days += isLeap(y) ? 366 : 365;
  for (int m = 1; m < month; ++m) days += DAYS_IN_MONTH[m - 1] + (m == 2 && isLeap(year) ? 1 : 0);
  return days + day - 1;
}

// Kebalikan daysSinceEpoch: hari sejak epoch -> tahun/bulan/tanggal.
void civilFromDays(int64_t days, int& year, int& month, int& day) {
  year = 1970;
  while (true) {
    int length = isLeap(year) ? 366 : 365;
    if (days < length) break;
    days -= length;
    ++year;
  }
  month = 1;
  while (true) {
    int length = DAYS_IN_MONTH[month - 1] + (month == 2 && isLeap(year) ? 1 : 0);
    if (days < length) break;
    days -= length;
    ++month;
  }
  day = static_cast<int>(days) + 1;
}

}  // namespace

namespace IsoTime {

int64_t parse(const char* text) {
  if (!text) return 0;
  const size_t length = strlen(text);
  if (length < 20 || length > 30 || text[length - 1] != 'Z') return 0;
  if (text[4] != '-' || text[7] != '-' || text[10] != 'T' || text[13] != ':' || text[16] != ':') return 0;

  int year, month, day, hour, minute, second;
  if (!readNumber(text, 4, year) || !readNumber(text + 5, 2, month) || !readNumber(text + 8, 2, day) ||
      !readNumber(text + 11, 2, hour) || !readNumber(text + 14, 2, minute) || !readNumber(text + 17, 2, second))
    return 0;

  // Pecahan detik opsional: ".123Z"; diabaikan nilainya.
  if (length > 20) {
    if (text[19] != '.' || length < 22) return 0;
    for (size_t i = 20; i < length - 1; ++i)
      if (text[i] < '0' || text[i] > '9') return 0;
  }

  if (year < 2020 || year > 2099 || month < 1 || month > 12 || hour > 23 || minute > 59 || second > 59) return 0;
  const int monthLength = DAYS_IN_MONTH[month - 1] + (month == 2 && isLeap(year) ? 1 : 0);
  if (day < 1 || day > monthLength) return 0;

  return ((daysSinceEpoch(year, month, day) * 24 + hour) * 60 + minute) * 60 + second;
}

void format(int64_t epochSeconds, char* out) {
  if (epochSeconds < 0) epochSeconds = 0;
  int year, month, day;
  civilFromDays(epochSeconds / 86400, year, month, day);
  const int64_t secondsOfDay = epochSeconds % 86400;
  // Modulo hanya untuk meyakinkan compiler soal lebar field; nilainya sudah dalam rentang.
  snprintf(out, TEXT_SIZE, "%04u-%02u-%02uT%02u:%02u:%02uZ", static_cast<unsigned>(year) % 10000u,
           static_cast<unsigned>(month) % 100u, static_cast<unsigned>(day) % 100u,
           static_cast<unsigned>(secondsOfDay / 3600) % 100u, static_cast<unsigned>(secondsOfDay / 60 % 60),
           static_cast<unsigned>(secondsOfDay % 60));
}

}  // namespace IsoTime
