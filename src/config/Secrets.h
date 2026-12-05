#pragma once
// Pintu masuk tunggal untuk rahasia perangkat.
// Memakai include/DeviceConfig.h bila ada, kalau tidak memakai contoh kosong.
#if __has_include("DeviceConfig.h")
#include "DeviceConfig.h"
#else
#include "DeviceConfig.example.h"
#endif

// DeviceConfig.h versi lama juga berisi mode & parameter pendingin. Sekarang semua itu
// ada di config/AppConfig.h, jadi makro lama dinetralkan agar tidak bentrok.
#if defined(SIMULATION_MODE) || defined(COOLING_CONFIGURED) || defined(COOL_TARGET_C)
#warning "DeviceConfig.h berisi pengaturan lama (mode/pendingin) yang sudah tidak dipakai; boleh dihapus."
#endif
#undef SIMULATION_MODE
#undef HARDWARE_CONFIRMED
#undef WIFI_DIAGNOSTIC_ONLY
#undef COOLING_CONFIGURED
#undef COOL_TARGET_C
#undef COOL_HYSTERESIS_C
#undef COOL_MIN_C
#undef COOL_MAX_MS
#undef DEMO_LOCKOUT_RESET
#undef DEMO_LCD_RESET_KEY
#undef DEMO_LCD_TRIPLE_RESET
#undef DEMO_COOLING_TEST
#undef OBJECT_ENTER_CM
#undef OBJECT_EXIT_CM
