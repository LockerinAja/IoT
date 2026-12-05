#include "MqttLink.h"

#include <ESP8266WiFi.h>
#include <MQTT.h>
#include <WiFiClientSecureBearSSL.h>

#include "config/AppConfig.h"
#include "config/Secrets.h"
#include "protocol/Messages.h"

using namespace AppConfig;

namespace {

// Semua objek jaringan statis: dialokasikan sekali saat boot.
BearSSL::WiFiClientSecure transport;
BearSSL::Session tlsSession;
MQTTClient client(MQTT_RX_BUFFER, MQTT_TX_BUFFER);

MqttLink::MessageHandler messageHandler = nullptr;
char topicPrefix[64];
size_t topicPrefixLength = 0;
bool wasConnected = false;
bool fragmentProbed = false;
uint32_t retryAt = 0;
uint32_t retryDelay = RECONNECT_MIN_MS;

// Gabungkan prefix lokasi dan suffix menjadi topic penuh.
bool buildTopic(const char* suffix, char* out, size_t size) {
  const int written = snprintf(out, size, "%s%s", topicPrefix, suffix);
  return written > 0 && static_cast<size_t>(written) < size;
}

// Callback library MQTT: buang prefix lokasi lalu teruskan ke handler aplikasi.
void onRawMessage(MQTTClient*, char topic[], char payload[], int length) {
  if (!messageHandler || length < 0 || strncmp(topic, topicPrefix, topicPrefixLength) != 0) return;
  messageHandler(topic + topicPrefixLength, payload, static_cast<size_t>(length));
}

// Cek sekali apakah broker mendukung buffer TLS kecil (MFLN). Hemat ±12 KB RAM bila ya.
void chooseTlsBuffers() {
  if (fragmentProbed) return;
  fragmentProbed = true;
  const bool small = BearSSL::WiFiClientSecure::probeMaxFragmentLength(MQTT_HOST, MQTT_PORT, TLS_RX_SMALL);
  transport.setBufferSizes(small ? TLS_RX_SMALL : TLS_RX_FULL, TLS_TX);
  Serial.printf_P(PSTR("[TLS] buffer rx=%u (MFLN %s)\n"), small ? TLS_RX_SMALL : TLS_RX_FULL,
                  small ? "didukung" : "tidak didukung");
}

// Satu percobaan TLS + login MQTT. true bila berhasil.
bool tryConnect() {
  chooseTlsBuffers();
  Serial.printf_P(PSTR("[MQTT] menyambung... heap=%u blokTerbesar=%u\n"), ESP.getFreeHeap(), ESP.getMaxFreeBlockSize());

  char clientId[48];
  snprintf(clientId, sizeof(clientId), "dev-%s", LOCATION_ID);
  if (client.connect(clientId, MQTT_USERNAME, MQTT_PASSWORD)) {
    Serial.printf_P(PSTR("[MQTT] login OK, heap=%u blokTerbesar=%u\n"), ESP.getFreeHeap(), ESP.getMaxFreeBlockSize());
    return true;
  }

  char tlsError[64] = {};
  const int tlsCode = transport.getLastSSLError(tlsError, sizeof(tlsError));
  Serial.printf_P(PSTR("[MQTT] gagal: mqtt=%d connack=%d tls=%d %s\n"), static_cast<int>(client.lastError()),
                  static_cast<int>(client.returnCode()), tlsCode, tlsError);
  transport.stop();  // bebaskan buffer TLS sebelum percobaan berikutnya
  return false;
}

}  // namespace

namespace MqttLink {

void begin(MessageHandler handler) {
  messageHandler = handler;
  topicPrefixLength = snprintf(topicPrefix, sizeof(topicPrefix), "locker/%s/", LOCATION_ID);

  static BearSSL::X509List trustAnchors(MQTT_ROOT_CA);
  transport.setTrustAnchors(&trustAnchors);
  transport.setSession(&tlsSession);  // resume sesi TLS: reconnect lebih cepat & ringan
  transport.setTimeout(TLS_TIMEOUT_MS);

  client.begin(MQTT_HOST, MQTT_PORT, transport);
  client.onMessageAdvanced(onRawMessage);
  client.setOptions(MQTT_KEEPALIVE_S, false, 5000);  // sesi persisten sesuai kontrak

  char willTopic[80];
  buildTopic("status", willTopic, sizeof(willTopic));
  client.setWill(willTopic, Messages::offlineStatus(), true, 1);

  if (!MQTT_HOST[0]) Serial.println(F("[MQTT] MQTT_HOST kosong di DeviceConfig.h"));
}

bool maintain(uint32_t nowMs, bool networkReady) {
  if (client.connected()) {
    client.loop();
    return false;
  }

  if (wasConnected) {
    wasConnected = false;
    transport.stop();
    Serial.printf_P(PSTR("[MQTT] koneksi putus (error=%d)\n"), static_cast<int>(client.lastError()));
  }
  if (!networkReady || !MQTT_HOST[0] || static_cast<int32_t>(nowMs - retryAt) < 0) return false;

  if (tryConnect()) {
    wasConnected = true;
    retryDelay = RECONNECT_MIN_MS;
    return true;
  }
  retryAt = millis() + retryDelay;  // millis() terbaru: handshake bisa makan beberapa detik
  retryDelay = retryDelay * 2 > RECONNECT_MAX_MS ? RECONNECT_MAX_MS : retryDelay * 2;
  return false;
}

bool connected() { return client.connected(); }

bool publish(const char* suffix, const char* payload, size_t length, bool retained, int qos) {
  char topic[112];
  if (!client.connected() || !buildTopic(suffix, topic, sizeof(topic))) return false;
  return client.publish(topic, payload, static_cast<int>(length), retained, qos);
}

bool subscribe(const char* suffix, int qos) {
  char topic[112];
  return client.connected() && buildTopic(suffix, topic, sizeof(topic)) && client.subscribe(topic, qos);
}

}  // namespace MqttLink
