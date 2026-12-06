# ChillPod IoT — Firmware NodeMCU ESP8266

Firmware locker pintar untuk satu lokasi dengan satu box. Board terhubung ke EMQX Cloud (MQTT over TLS)
dan mengikuti kontrak `MQTT.md` v1 dari repo backend. Riwayat perubahan ada di `CHANGELOG.md`.

## Struktur kode

```
src/
  main.cpp       Merangkai modul: urutan start (setup) dan siklus kerja (loop)
  config/        AppConfig.h (pin, waktu, pendingin, kapasitas) · Secrets.h (memuat DeviceConfig.h)
  net/           WifiManager · TimeSync (NTP) · MqttLink (TLS + MQTT, reconnect 1–30 dtk)
  protocol/      Types · Messages (format JSON kontrak) · IsoTime · Uuid · PinHash (SHA-256)
  storage/       Storage (LittleFS) · ConfigStore (PIN) · DeviceState · EventQueue · CommandCache
  box/           Relay · Lock · Cooler + CoolingPolicy · Sensors · Indicators
  ui/            Keypad · Display (LCD) · PinInput · PinGuard (lockout) · SerialConsole
  app/           BoxController · AccessController · CommandHandler · MessageRouter · Telemetry
                 · EventReporter · Diagnostics
  demo/          DemoShortcuts (hanya di-build bila ENABLE_DEMO_SHORTCUTS = 1)
include/
  DeviceConfig.example.h   Contoh rahasia; salin ke DeviceConfig.h (diabaikan git)
test/
  host_tests.cpp           Tes logika murni di laptop (python test/run_host_tests.py)
```

Aturan alur data: `net` tidak tahu soal box, `box` tidak tahu soal jaringan, dan `app` yang menghubungkan keduanya.
Pesan MQTT masuk diproses di callback hanya sampai tahap antre. Semua publish dikerjakan di `loop()`.

## Memori (alasan utama refactor)

Firmware lama sering restart saat Wi-Fi putus-sambung karena kehabisan RAM (OOM). Penyebabnya: journal dan config
disimpan utuh sebagai JSON di RAM, ada inbox `String`, dan client MQTT dihapus lalu dibuat ulang setiap reconnect
sehingga heap terpecah-pecah. Sekarang:

- Client MQTT (buffer 4096/512) dibuat sekali saat boot dan tidak pernah dihapus.
- Buffer TLS 4096 byte bila broker mendukung MFLN (EMQX Cloud mendukung), bukan 16 KB.
- PIN disimpan sebagai struct biner ringkas (maksimal 12 PIN untuk box ini). Payload config mentah disimpan di flash.
- Antrean 100 event disimpan di file flash (`/events.bin`), bukan di RAM.
- Cache 32 command dan state kecil disimpan sebagai struct biner berukuran tetap dengan CRC.
- Pesan keluar ditulis dengan `snprintf` ke buffer tetap, tanpa alokasi heap.

Baris `[STATUS]` di Serial (tiap 10 detik) menampilkan `heap`, `blok` (blok bebas terbesar), dan `frag`.
Nilai yang sehat setelah MQTT online: heap stabil dan tidak terus turun, blok di atas ±8 KB.

## Setup

1. Salin `include/DeviceConfig.example.h` ke `include/DeviceConfig.h`, lalu isi Wi-Fi, broker, LOCATION_ID, BOX_ID,
   dan root CA. Baris lama seperti `SIMULATION_MODE`, `COOLING_CONFIGURED`, dan `COOL_*` boleh dihapus. Kalau masih
   ada, build hanya menampilkan peringatan.
2. Pengaturan lain (pin, suhu, waktu) diubah di `src/config/AppConfig.h`.
3. PlatformIO → **Upload**, lalu **Monitor** (115200). Jangan pilih Erase Flash atau Upload Filesystem.
4. Saat upload lewat USB, ikuti aturan wiring: **cabut kabel VIN dulu, baru colok USB**.

## Perilaku utama

| Bagian | Perilaku |
| --- | --- |
| PIN keypad | 10 karakter `0-9 A-D`. `*` hapus satu, `#` kirim. Input hilang setelah 30 detik tanpa tombol. Dicek offline dengan SHA-256(salt‖PIN) terhadap config tersimpan. |
| Lockout | 5 kali PIN salah → keypad terkunci 180 detik (tetap berlaku setelah reboot) + event `keypad_lockout`. |
| Kunci | Terbuka 5 detik lalu terkunci otomatis lewat timer (tetap jalan walau loop tertahan). |
| Pendingin | Dikendalikan **hanya** oleh flag `cooling` (boolean, per box di array `box`) pada config BE: `false` = langsung mati, `true` = boleh jalan. Syarat tambahan: ada booking berjalan (customer PIN box ini berlaku sekarang), ada barang, pintu tertutup, suhu valid. Bila boleh: termostat ON ≥ 20 °C, OFF ≤ 15 °C. Saat `cooling` berubah `false`→`true`, cooler langsung nyala selama suhu > 15 °C (tidak menunggu 20 °C). |
| Cutoff | `too_cold` bila ≤ 5 °C. `run_too_long` bila 10 menit menyala suhu turun < 1 °C padahal masih di atas 20 °C. Cutoff dilepas saat barang diambil, flag cooling berubah, atau command reset. |
| Command | unlock, activate/deactivate (yang lebih baru antara issuedAt dan generatedAt config yang menang), maintenance on/off, reset. `cooler_off` tidak dipakai lagi (dibalas `unsupported`). Command ganda dibalas dengan hasil tersimpan tanpa dijalankan ulang. |
| Event | door_opened/closed, object_appeared/removed, pin_used, thermal_cutoff, keypad_lockout. Disimpan dulu ke flash, lalu dikirim berurutan. |
| Rutin | reading tiap 5 detik (QoS 0), status tiap 60 detik (retained), pong untuk setiap ping. |
| Offline | Keypad, kunci, dan pendingin tetap jalan dari config tersimpan; event diantre lalu dikirim setelah reconnect. |

Perintah Serial: `lcd reset` untuk menginisialisasi ulang LCD.

Shortcut demo (`123#` restart, `###` hapus lockout / reset LCD, `***` pendingin 5 detik) **tidak di-build**
secara default. Untuk mengaktifkan, ubah `ENABLE_DEMO_SHORTCUTS` menjadi `1` di `src/config/AppConfig.h`.
Siapa pun di depan keypad bisa memakai shortcut ini.

## Hardware

Wiring mengikuti `WIRING.md` dengan perubahan berikut:

- Peltier dan fan sekarang di **relay 2 saja** (IN2 ← D0). IN1 tidak dipakai. LED kuning masih di D0.
- Relay dikendalikan dengan cara "OFF = pin mengambang" (`RELAY_OFF_FLOATING` di AppConfig). Cara ini aman baik
  pin VCC sinyal relay di 3V3 maupun 5V.
- **Relay redup / tidak klik:** dengan jumper JD-VCC dilepas dan VCC sinyal di 3V3, arus ke LED optocoupler hanya
  kurang dari 1 mA (3,3 V dikurangi ±1,2 V LED opto, ±1,8 V LED indikator, dan ±0,2 V tegangan pin; sisanya
  hanya ±0,1 V lewat resistor 1 kΩ). Itu tidak cukup untuk menarik kumparan. Solusinya: pindahkan **pin VCC (header 6 pin) relay dari 3V3 ke 5V buck**. Jumper
  JD-VCC tetap dilepas, JD-VCC tetap ke 5V. Karena firmware membuat pin mengambang saat OFF, relay tetap bisa mati
  walau VCC 5V.

## Tes

- **Host (laptop):** `python test/run_host_tests.py`. Butuh g++ dan OpenSSL, serta build firmware sekali agar
  ArduinoJson terunduh. Mencakup test vector hash PIN dari MQTT.md, format pesan, termostat dan cutoff, lockout,
  input PIN, dan shortcut demo.
- **Board:**
  1. Relay tanpa beban.
  2. LCD dan keypad.
  3. Sensor.
  4. PIN dari config, lalu unlock.
  5. Command dari backend.
  6. Cabut Wi-Fi dan pasang lagi: pastikan tidak ada restart dan heap kembali stabil.
  7. Pendingin.
