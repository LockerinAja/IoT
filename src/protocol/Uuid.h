#pragma once
// Validasi dan pembuatan UUID teks (36 karakter) untuk pinId, eventId, commandId.
#include <stddef.h>
#include <stdint.h>

namespace Uuid {

constexpr size_t TEXT_SIZE = 37;  // 36 karakter + '\0'

// true bila text berbentuk xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx (hex).
bool isValid(const char* text);

// Buat UUID v4 dari 16 byte acak ke out (minimal TEXT_SIZE byte).
void fromRandomBytes(const uint8_t bytes[16], char* out);

// Simpan UUID teks sebagai 16 byte (hemat RAM/flash). false bila tidak valid.
bool toBytes(const char* text, uint8_t out[16]);

// Kebalikan toBytes: 16 byte -> teks UUID huruf kecil.
void fromBytes(const uint8_t bytes[16], char* out);

}  // namespace Uuid
