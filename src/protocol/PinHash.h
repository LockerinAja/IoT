#pragma once
// Hash PIN sesuai MQTT.md bagian 6: SHA-256(salt_bytes || pin_ascii).
#include <stddef.h>
#include <stdint.h>

namespace PinHash {

constexpr size_t SALT_BYTES = 16;
constexpr size_t HASH_BYTES = 32;

// Ubah teks hex huruf kecil sepanjang 2*size menjadi byte. false bila format salah.
bool decodeHex(const char* hex, uint8_t* out, size_t size);

// Hitung SHA-256(salt || pin) ke digest (32 byte).
void compute(const uint8_t salt[SALT_BYTES], const char* pin, size_t pinLength, uint8_t digest[HASH_BYTES]);

// Bandingkan dua digest dalam waktu konstan.
bool equals(const uint8_t a[HASH_BYTES], const uint8_t b[HASH_BYTES]);

}  // namespace PinHash
