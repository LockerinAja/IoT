#pragma once
// Koneksi MQTT over TLS ke EMQX (MQTT.md bagian 2, 3, 7).
// Client MQTT dan buffernya dibuat SEKALI saat boot dan tidak pernah dihapus,
// sehingga reconnect tidak memecah-mecah heap (penyebab restart sebelumnya).
#include <stddef.h>
#include <stdint.h>

namespace MqttLink {

// Dipanggil untuk setiap pesan masuk. suffix = topic tanpa "locker/{locId}/".
// payload diakhiri '\0' dan hanya valid selama callback berjalan.
using MessageHandler = void (*)(const char* suffix, const char* payload, size_t length);

// Siapkan TLS, LWT, dan callback. Panggil sekali di setup().
void begin(MessageHandler handler);

// Jaga koneksi: proses pesan masuk, atau coba sambung ulang dengan backoff 1-30 detik.
// Mengembalikan true tepat sekali setiap kali koneksi BARU terbentuk.
bool maintain(uint32_t nowMs, bool networkReady);

// true bila tersambung ke broker.
bool connected();

// Kirim payload ke "locker/{locId}/{suffix}". false bila gagal / tidak tersambung.
bool publish(const char* suffix, const char* payload, size_t length, bool retained, int qos);

// Subscribe ke "locker/{locId}/{suffix}".
bool subscribe(const char* suffix, int qos);

}  // namespace MqttLink
