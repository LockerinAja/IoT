#include "Uuid.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace Uuid {

bool isValid(const char* text) {
  if (!text || strlen(text) != 36) return false;
  for (int i = 0; i < 36; ++i) {
    const bool dashPosition = i == 8 || i == 13 || i == 18 || i == 23;
    if (dashPosition ? text[i] != '-' : !isxdigit(static_cast<unsigned char>(text[i]))) return false;
  }
  return true;
}

void fromRandomBytes(const uint8_t bytes[16], char* out) {
  uint8_t b[16];
  memcpy(b, bytes, sizeof(b));
  b[6] = (b[6] & 0x0F) | 0x40;  // versi 4
  b[8] = (b[8] & 0x3F) | 0x80;  // varian RFC 4122
  fromBytes(b, out);
}

bool toBytes(const char* text, uint8_t out[16]) {
  if (!isValid(text)) return false;
  int index = 0;
  for (int i = 0; i < 36; i += 2) {
    if (text[i] == '-') ++i;
    char pair[3] = {text[i], text[i + 1], '\0'};
    out[index++] = static_cast<uint8_t>(strtoul(pair, nullptr, 16));
  }
  return index == 16;
}

void fromBytes(const uint8_t b[16], char* out) {
  snprintf(out, TEXT_SIZE, "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x", b[0], b[1], b[2],
           b[3], b[4], b[5], b[6], b[7], b[8], b[9], b[10], b[11], b[12], b[13], b[14], b[15]);
}

}  // namespace Uuid
