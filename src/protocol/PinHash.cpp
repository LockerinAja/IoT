#include "PinHash.h"

#include <bearssl/bearssl_hash.h>

namespace {

// Nilai satu karakter hex huruf kecil, -1 bila bukan hex huruf kecil.
int hexValue(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}

}  // namespace

namespace PinHash {

bool decodeHex(const char* hex, uint8_t* out, size_t size) {
  if (!hex) return false;
  for (size_t i = 0; i < size; ++i) {
    const int high = hexValue(hex[i * 2]);
    const int low = high < 0 ? -1 : hexValue(hex[i * 2 + 1]);
    if (low < 0) return false;
    out[i] = static_cast<uint8_t>(high << 4 | low);
  }
  return hex[size * 2] == '\0';
}

void compute(const uint8_t salt[SALT_BYTES], const char* pin, size_t pinLength, uint8_t digest[HASH_BYTES]) {
  br_sha256_context context;
  br_sha256_init(&context);
  br_sha256_update(&context, salt, SALT_BYTES);
  br_sha256_update(&context, pin, pinLength);
  br_sha256_out(&context, digest);
}

bool equals(const uint8_t a[HASH_BYTES], const uint8_t b[HASH_BYTES]) {
  uint8_t difference = 0;
  for (size_t i = 0; i < HASH_BYTES; ++i) difference |= a[i] ^ b[i];
  return difference == 0;
}

}  // namespace PinHash
