#pragma once
// Jam UTC dari NTP. Perangkat tidak mengirim apa pun dan tidak menerima PIN sebelum jam tersinkron.
#include <stdint.h>

namespace TimeSync {

// Mulai sinkronisasi NTP (berjalan di latar belakang oleh SDK).
void begin();

// true bila jam sudah tersinkron.
bool synced();

// Detik epoch UTC saat ini (0 bila belum tersinkron).
int64_t now();

}  // namespace TimeSync
