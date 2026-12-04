#pragma once
// Copy to DeviceConfig.h (ignored by git). Never commit credentials.
#define WIFI_SSID ""
#define WIFI_PASSWORD ""
#define MQTT_HOST ""
#define MQTT_PORT 8883
#define MQTT_USERNAME "" // dev-{locId}
#define MQTT_PASSWORD ""
#define LOCATION_ID "00000000-0000-0000-0000-000000000000"
#define BOX_ID "00000000-0000-0000-0000-000000000000"
// PEM root CA for your broker. TLS verification is mandatory.
static const char MQTT_ROOT_CA[] PROGMEM = R"PEM(
-----BEGIN CERTIFICATE-----
REPLACE_WITH_BROKER_ROOT_CA
-----END CERTIFICATE-----
)PEM";
// Default: simulation. Set SIMULATION_MODE=0 and HARDWARE_CONFIRMED=1 only after checking wiring.
#define SIMULATION_MODE 1
#define HARDWARE_CONFIRMED 0
// Cooling remains disabled until all values below are chosen and calibrated.
#define COOLING_CONFIGURED 0
#define COOL_TARGET_C NAN
#define COOL_HYSTERESIS_C NAN
#define COOL_MIN_C NAN
#define COOL_MAX_MS 0UL