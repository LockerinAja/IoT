#pragma once
// Salin menjadi DeviceConfig.h (diabaikan git). Jangan pernah commit kredensial.
// Pengaturan lain (pin, pendingin, waktu) ada di src/config/AppConfig.h.
#define WIFI_SSID ""
#define WIFI_PASSWORD ""
#define MQTT_HOST ""
#define MQTT_PORT 8883
#define MQTT_USERNAME ""  // dev-{locId}
#define MQTT_PASSWORD ""
#define LOCATION_ID "00000000-0000-0000-0000-000000000000"
#define BOX_ID "00000000-0000-0000-0000-000000000000"
// Root CA (PEM) broker. Verifikasi TLS wajib.
static const char MQTT_ROOT_CA[] PROGMEM = R"PEM(
-----BEGIN CERTIFICATE-----
REPLACE_WITH_BROKER_ROOT_CA
-----END CERTIFICATE-----
)PEM";
