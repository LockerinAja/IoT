#pragma once
// Konversi waktu UTC ISO 8601 ("2026-10-24T09:15:30Z") <-> detik epoch.
// Murni C++, tanpa Arduino, supaya bisa dites di laptop.
#include <stddef.h>
#include <stdint.h>

namespace IsoTime {

constexpr size_t TEXT_SIZE = 21;  // "YYYY-MM-DDTHH:MM:SSZ" + '\0'

// Parse timestamp UTC (boleh ada pecahan detik). Hasil 0 bila format tidak valid.
int64_t parse(const char* text);

// Tulis detik epoch sebagai teks UTC ke out (minimal TEXT_SIZE byte).
void format(int64_t epochSeconds, char* out);

}  // namespace IsoTime
