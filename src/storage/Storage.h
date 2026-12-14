#pragma once
// Akses flash LittleFS: mount, tulis atomik (file .tmp lalu rename),
// dan simpan/muat struct biner dengan penanda + CRC agar file rusak terdeteksi.
#include <stddef.h>
#include <stdint.h>

namespace Storage {

// Mount LittleFS. Format otomatis hanya bila belum pernah diformat.
bool begin();

// true bila filesystem siap dipakai.
bool ready();

// Tulis data ke path secara atomik. false bila gagal.
bool writeAtomic(const char* path, const void* data, size_t length);

// Simpan struct biner beserta penanda (magic) dan CRC.
bool saveRecord(const char* path, uint32_t magic, const void* data, size_t length);

// Muat struct biner. false bila file tidak ada, ukuran/penanda beda, atau CRC salah.
bool loadRecord(const char* path, uint32_t magic, void* data, size_t length);

}  // namespace Storage
