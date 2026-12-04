#pragma once
#include <Arduino.h>
#ifndef WIFI_DIAGNOSTIC_ONLY
#define WIFI_DIAGNOSTIC_ONLY 0
#endif
// Wiring supplied 14 November. GPIO numbers, not D-label numbers.
#ifndef SIMULATION_MODE
#define SIMULATION_MODE 1
#endif
#ifndef HARDWARE_CONFIRMED
#define HARDWARE_CONFIRMED 0
#endif
#define HARDWARE_ACTIVE (!SIMULATION_MODE && HARDWARE_CONFIRMED)
// Temporary LCD-only diagnostic in simulation. No relay GPIO is configured.
#ifndef DEMO_LCD_RESET_KEY
#define DEMO_LCD_RESET_KEY 1
#endif
// Demo convenience only: anyone at the keypad can clear lockout.
#ifndef DEMO_LOCKOUT_RESET
#define DEMO_LOCKOUT_RESET 1
#endif
#ifndef DEMO_LCD_TRIPLE_RESET
#define DEMO_LCD_TRIPLE_RESET 1
#endif
#ifndef DEMO_COOLING_TEST
#define DEMO_COOLING_TEST 1
#endif
#ifndef COOLING_CONFIGURED
#define COOLING_CONFIGURED 0
#endif
#ifndef COOL_TARGET_C
#define COOL_TARGET_C NAN
#endif
#ifndef COOL_HYSTERESIS_C
#define COOL_HYSTERESIS_C NAN
#endif
#ifndef COOL_MIN_C
#define COOL_MIN_C NAN
#endif
#ifndef COOL_MAX_MS
#define COOL_MAX_MS 0UL
#endif
constexpr uint8_t LOCK_GPIO=13, COOL_GPIO=16, RED_GPIO=2, GREEN_GPIO=0;
constexpr uint8_t I2C_SDA_GPIO=4, I2C_SCL_GPIO=5;
constexpr uint8_t KEYPAD_ADDRESS=0x20, LCD_ADDRESS=0x27;
