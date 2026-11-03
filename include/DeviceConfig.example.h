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
// Simulation never drives GPIO. Keep enabled until a hardware adapter exists.
#define SIMULATION_MODE 1
