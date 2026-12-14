# ChillPod IoT — Firmware NodeMCU ESP8266

Firmware locker pintar untuk **satu lokasi dengan satu box** (versi firmware `1.0.2`, lihat `FIRMWARE_VERSION` di
`src/config/AppConfig.h`). Board terhubung ke EMQX Cloud (MQTT over TLS) dan mengikuti kontrak `MQTT.md` v1 dari
repo backend. Riwayat perubahan ada di `CHANGELOG.md`.

> `MQTT.md` (kontrak) dan `WIRING.md` (wiring) tidak ada di repo ini. Keduanya dirujuk dari repo/dokumen lain.

## Struktur proyek

```
platformio.ini     Env nodemcuv2 (espressif8266@4.2.1, LittleFS, monitor 115200)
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
  run_host_tests.py        Kompilasi + jalankan host_tests dengan g++
  broker_smoke.py          Smoke test ke broker sungguhan (lihat bagian Tes)
  requirements.txt         paho-mqtt untuk broker_smoke.py
  stubs/                   Header pengganti (pgmspace, bearssl) untuk build di laptop
demo-diaz/                 Proyek PlatformIO terpisah: program tes hardware tanpa Wi-Fi/MQTT
```

Aturan alur data: `net` tidak tahu soal box, `box` tidak tahu soal jaringan, dan `app` yang menghubungkan keduanya.
Pesan MQTT masuk diproses di callback hanya sampai tahap antre. Semua publish dikerjakan di `loop()`.

Library (dipin di `platformio.ini`): `256dpi/MQTT@2.5.2`, `bblanchon/ArduinoJson@7.4.2`,
`adafruit/DHT sensor library@1.4.6`, `marcoschwartz/LiquidCrystal_I2C@1.1.4`.

## Memori (alasan utama refactor)

Firmware lama sering restart saat Wi-Fi putus-sambung karena kehabisan RAM (OOM). Penyebabnya: journal dan config
disimpan utuh sebagai JSON di RAM, ada inbox `String`, dan client MQTT dihapus lalu dibuat ulang setiap reconnect
sehingga heap terpecah-pecah. Sekarang:

- Client MQTT (buffer RX 4096 / TX 512) dibuat sekali saat boot dan tidak pernah dihapus. Sesi TLS di-resume.
- Buffer TLS RX 4096 byte bila broker mendukung MFLN (dicek sekali), kalau tidak 16 KB.
- PIN disimpan sebagai struct biner ringkas (maksimal 12 PIN untuk box ini). Payload config mentah disimpan di flash.
- Antrean 100 event disimpan di file flash (`/events.bin`), bukan di RAM. Bila penuh, event paling lama dibuang.
- Cache 32 hasil command dan state kecil disimpan sebagai struct biner berukuran tetap dengan CRC.
- Pesan keluar ditulis dengan `snprintf` ke buffer tetap, tanpa alokasi heap.

File di LittleFS: `/config.json`, `/state.bin` (format `STA2`), `/events.bin` (`EVQ1`), `/commands.bin` (`CMD1`).

## Setup

1. Salin `include/DeviceConfig.example.h` ke `include/DeviceConfig.h`, lalu isi `WIFI_SSID`, `WIFI_PASSWORD`,
   `MQTT_HOST`, `MQTT_PORT` (8883), `MQTT_USERNAME` (`dev-{LOCATION_ID}`), `MQTT_PASSWORD`, `LOCATION_ID`, `BOX_ID`,
   dan `MQTT_ROOT_CA` (PEM). Verifikasi TLS wajib. Bila `DeviceConfig.h` tidak ada, build memakai file contoh yang
   kosong (Wi-Fi/MQTT tidak akan tersambung).
2. Baris lama seperti `SIMULATION_MODE`, `HARDWARE_CONFIRMED`, `COOLING_CONFIGURED`, `COOL_*`, dan
   `WIFI_DIAGNOSTIC_ONLY` sudah tidak dipakai. Kalau masih ada, `Secrets.h` menetralkannya dan build hanya
   menampilkan peringatan. Boleh dihapus.
3. Pengaturan lain (pin, suhu, waktu, kapasitas) diubah di `src/config/AppConfig.h`.
4. PlatformIO → **Upload**, lalu **Monitor** (115200, filter `esp8266_exception_decoder`). Jangan pilih Erase Flash
   atau Upload Filesystem (config, state, dan antrean event tersimpan di LittleFS).
5. Saat upload lewat USB, ikuti aturan wiring: **cabut kabel VIN dulu, baru colok USB**.

## Konfigurasi utama (`src/config/AppConfig.h`)

| Kelompok | Nilai |
| --- | --- |
| Kunci | Terbuka `UNLOCK_DURATION_MS` = 5 detik |
| Pendingin | ON ≥ **18 °C**, OFF ≤ **13 °C**, cutoff `too_cold` ≤ 5 °C, cek efektivitas tiap 10 menit (turun minimal 1 °C) |
| Keypad | PIN 10 karakter, timeout input 30 detik, lockout 5 kali salah → 180 detik, polling 30 ms |
| Sensor | DHT22 tiap 2,5 detik · sonar tiap 250 ms (ada barang ≤ 15 cm, kosong ≥ 18 cm, 3 pembacaan stabil, basi setelah 2 detik) · reed A0 tiap 200 ms (tertutup < 300, terbuka > 700) |
| Jaringan | Keepalive 30 detik, TLS timeout 15 detik, reconnect 1→30 detik (eksponensial) |
| Interval | reading 5 detik, status 60 detik, log diagnostik Serial 10 detik |
| Kapasitas | 12 PIN aktif, 8 catatan PIN sekali pakai terpakai, 100 event, 32 cache command, inbox 4 command / 2 ping |
| Relay | `RELAY_OFF_FLOATING = true` |
| Demo | `ENABLE_DEMO_SHORTCUTS 0` (bisa juga di-set lewat `build_flags = -DENABLE_DEMO_SHORTCUTS=1`) |

## MQTT

Client ID `dev-{LOCATION_ID}`, sesi persisten (clean session = false). Prefix topic: `locker/{LOCATION_ID}/`.
Semua pesan memakai `"v":1` dan waktu ISO 8601 UTC. Tidak ada pesan yang dikirim sebelum NTP tersinkron
(`pool.ntp.org`, `time.google.com`).

| Arah | Topic (setelah prefix) | QoS / retain | Isi |
| --- | --- | --- | --- |
| Kirim | `status` | 1, retained | `{"state":"online","fw":"1.0.2","boxCount":1}` saat connect dan tiap 60 detik. Last Will: `{"state":"offline"}` |
| Kirim | `box/{BOX_ID}/reading` | 0 | `temperatureC`, `humidityPct` (null bila DHT gagal), `objectPresent`, `doorOpen`, `locked`, `coolerOn` |
| Kirim | `box/{BOX_ID}/event` | 1 | Event box (lihat tabel perilaku), dengan `eventId` dan `queued` |
| Kirim | `event` | 1 | Event lokasi: `keypad_lockout` (`until`, `failedAttempts`) |
| Kirim | `command-result` | 1 | `commandId`, `boxId`, `ok`, `error` (`expired` / `unknown_box` / `unsupported` / null) |
| Kirim | `pong` | 1 | `pingId` dari ping |
| Terima | `config` | 1 | Flag box dan daftar PIN |
| Terima | `command` | 1 | `commandId`, `boxId`, `type`, `issuedAt`, `expiresAt` |
| Terima | `ping` | 1 | `pingId` |

Urutan saat tersambung: publish status online → subscribe `command`, `config`, `ping` → event antrean dikirim di loop.

**Config** diterima bila `v` = 1, `revision` > revisi tersimpan, `generatedAt` valid, dan array `box` memuat
`BOX_ID` ini dengan `enabled` dan `cooling` bertipe boolean. Hanya PIN dengan `boxId` ini yang disimpan
(maksimal 12, sisanya diabaikan). Satu PIN rusak (type bukan `customer`/`delivery`, salt/hash/pinId tidak valid,
`validTo` ≤ `validFrom`, atau PIN `delivery` yang bukan `singleUse`) membuat seluruh config ditolak.
Config dengan revisi sama/lebih lama dicatat `[CONFIG] diabaikan` (mis. pesan retained saat reconnect).

## Perilaku utama

| Bagian | Perilaku |
| --- | --- |
| PIN keypad | 10 karakter `0-9 A-D`. `*` hapus satu, `#` kirim. Input hilang setelah 30 detik tanpa tombol. Dicek offline dengan SHA-256(salt‖PIN) terhadap config tersimpan, hanya PIN yang berlaku pada waktu sekarang. PIN sekali pakai ditandai terpakai. Keypad baru bisa dipakai setelah jam tersinkron, config ada, dan box tidak di-deactivate. |
| Lockout | 5 kali PIN salah → keypad terkunci 180 detik (tetap berlaku setelah reboot) + event `keypad_lockout`. PIN benar me-reset hitungan. |
| Kunci | Terbuka 5 detik lalu terkunci otomatis lewat timer (tetap jalan walau loop tertahan). |
| Pendingin | Dikendalikan **hanya** oleh flag `cooling` (boolean, per box di array `box`) pada config BE: `false` = langsung mati, `true` = boleh jalan. Syarat tambahan: ada booking berjalan (customer PIN box ini berlaku sekarang), ada barang (pembacaan sonar masih baru), pintu tertutup, suhu valid. Bila boleh: termostat ON ≥ 18 °C, OFF ≤ 13 °C. Saat `cooling` berubah `false`→`true`, cooler langsung nyala selama suhu > 13 °C (tidak menunggu 18 °C). |
| Cutoff | `too_cold` bila ≤ 5 °C. `run_too_long` bila dalam 10 menit menyala suhu turun < 1 °C padahal masih di atas 18 °C. Cutoff dilepas saat barang diambil, flag cooling berubah, atau command reset. |
| Command | `unlock` (tetap jalan walau box di-deactivate), `activate`/`deactivate` (yang lebih baru antara `issuedAt` command dan `generatedAt` config yang menang; disimpan di flash), `maintenance_on`/`maintenance_off`, `reset` (kunci, cooler mati, cutoff dilepas, status pintu/barang dibaca ulang tanpa event palsu). Nama type tidak peka huruf besar/kecil. Type lain (termasuk `cooler_off`) dibalas `unsupported`. Command kedaluwarsa → `expired`, box lain → `unknown_box`. Command ganda dibalas dengan hasil tersimpan tanpa dijalankan ulang. Hasil yang belum terkirim dikirim ulang setelah reconnect. |
| Maintenance | Hanya mengubah tampilan LCD (`MAINTENANCE`) dan mematikan LED hijau. Keypad tetap bisa dipakai. Status ini tidak disimpan di flash (hilang setelah reboot). |
| Event | `door_opened`/`door_closed`, `object_appeared`/`object_removed`, `pin_used` (`pinId`, `pinType`), `thermal_cutoff` (`reason`), `keypad_lockout`. Disimpan dulu ke flash, lalu dikirim berurutan (dibuang dari antrean setelah PUBACK). Event yang terjadi sebelum NTP tersinkron tidak dicatat. |
| Rutin | reading tiap 5 detik (QoS 0), status tiap 60 detik (retained), pong untuk setiap ping. |
| Offline | Keypad, kunci, dan pendingin tetap jalan dari config tersimpan; event diantre lalu dikirim setelah reconnect. |

### LCD dan LED

- LCD 16x2 (I2C 0x27). Layar idle: baris 1 `ONLINE`/`OFFLINE` + suhu, baris 2 `WAIT TIME/CONFIG`, `MAINTENANCE`,
  `DISABLED`, atau status `OPEN/SHUT FULL/EMPTY COOL`. Saat mengetik: `PIN #=OK *=DEL`. Pesan singkat 3 detik:
  `ACCESS GRANTED`, `ACCESS DENIED`. Saat lockout: `KEYPAD LOCKED` + sisa detik.
- LED merah (D4) = box ada isi. LED hijau (D3) = box siap dipakai (jam + config OK, aktif, bukan maintenance,
  kosong, tidak lockout). LED kuning ikut relay pendingin secara hardware.

### Serial Monitor

- Log berawalan `[BOOT]`, `[WIFI]`, `[TLS]`, `[MQTT]`, `[CONFIG]`, `[CMD]`, `[EVENT]`, `[ACCESS]`, `[BOX]`,
  `[COOL]`, `[STORAGE]`. PIN tidak pernah dicetak.
- Tiap 10 detik dicetak tiga baris diagnostik:
  - `[STATUS]` wifi/time/mqtt/config, jumlah PIN, antrean event, `heap`, `blok` (blok bebas terbesar), `frag`.
    Nilai yang sehat setelah MQTT online: heap stabil dan tidak terus turun, blok di atas ±8 KB.
  - `[SENSOR]` suhu, kelembapan, nilai reed, pintu, jarak, barang.
  - `[COOL]` izin, flag BE, booking, output, cutoff, kunci, sisa lockout.
- Perintah: `lcd reset` untuk menginisialisasi ulang LCD.

### Shortcut demo

Shortcut demo (`123#` restart, `###` hapus lockout bila keypad terkunci / reset LCD bila tidak, `***` pendingin
5 detik tanpa syarat) **tidak di-build** secara default. Untuk mengaktifkan, ubah `ENABLE_DEMO_SHORTCUTS` menjadi
`1` di `src/config/AppConfig.h`. Tidak ada autentikasi: siapa pun di depan keypad bisa memakai shortcut ini.

## Hardware

| Komponen | Pin NodeMCU (GPIO) |
| --- | --- |
| Relay IN3 → solenoid kunci | D7 (13) |
| Relay IN2 → peltier + fan (+ LED kuning) | D0 (16) |
| LED merah (active-LOW) | D4 (2) |
| LED hijau (active-LOW) | D3 (0) |
| DHT22 data | D6 (12) |
| HC-SR04 trig / echo (echo lewat pembagi tegangan) | D8 (15) / D5 (14) |
| I2C SDA / SCL (keypad PCF8574 0x20, LCD 0x27) | D2 (4) / D1 (5) |
| Reed switch pintu | A0 |

Wiring mengikuti `WIRING.md` dengan perubahan berikut:

- Peltier dan fan sekarang di **relay 2 saja** (IN2 ← D0). IN1 tidak dipakai. LED kuning masih di D0.
- Relay HW-316 active-LOW dikendalikan dengan cara "OFF = pin mengambang" (`RELAY_OFF_FLOATING` di AppConfig).
  Cara ini aman baik pin VCC sinyal relay di 3V3 maupun 5V.
- **Relay redup / tidak klik:** dengan jumper JD-VCC dilepas dan VCC sinyal di 3V3, arus ke LED optocoupler hanya
  kurang dari 1 mA (3,3 V dikurangi ±1,2 V LED opto, ±1,8 V LED indikator, dan ±0,2 V tegangan pin; sisanya
  hanya ±0,1 V lewat resistor 1 kΩ). Itu tidak cukup untuk menarik kumparan. Solusinya: pindahkan **pin VCC
  (header 6 pin) relay dari 3V3 ke 5V buck**. Jumper JD-VCC tetap dilepas, JD-VCC tetap ke 5V. Karena firmware
  membuat pin mengambang saat OFF, relay tetap bisa mati walau VCC 5V.

## Tes

- **Host (laptop):** `python test/run_host_tests.py`. Butuh g++ dan OpenSSL (`-lcrypto`), serta build firmware
  sekali agar ArduinoJson terunduh ke `.pio/libdeps/nodemcuv2`. Dikompilasi dengan `ENABLE_DEMO_SHORTCUTS=1`.
  Mencakup waktu ISO, UUID, test vector hash PIN dari MQTT.md, format/parse pesan, termostat dan cutoff
  (termasuk siklus baru `false`→`true`), lockout, input PIN, dan shortcut demo.
- **Broker:** `pip install -r test/requirements.txt`, isi env `MQTT_HOST`, `MQTT_USERNAME`, `MQTT_PASSWORD`,
  `LOCATION_ID`, `BOX_ID` (opsional `MQTT_PORT`, `MQTT_CA_FILE`), lalu
  `python test/broker_smoke.py --run-simulation`. Hanya untuk lokasi/box khusus tes karena mengirim command
  sungguhan. Menguji ping/pong, ejaan type command, `unsupported`, `expired`, dan balasan command ganda.
  Catatan: skrip ini masih mensyaratkan `fw` di status mengandung `sim` (sisa mode simulasi yang sudah dihapus),
  jadi dengan firmware sekarang skrip berhenti di pemeriksaan itu sampai baris tersebut disesuaikan.
- **Board:**
  1. Relay tanpa beban.
  2. LCD dan keypad.
  3. Sensor.
  4. PIN dari config, lalu unlock.
  5. Command dari backend.
  6. Cabut Wi-Fi dan pasang lagi: pastikan tidak ada restart dan heap kembali stabil.
  7. Pendingin.

## Demo hardware (`demo-diaz/`)

Proyek PlatformIO terpisah berisi program tes hardware dari Diaz (tanpa Wi-Fi, broker, `DeviceConfig.h`, atau
booking BE). Buka folder `demo-diaz/` sebagai proyek tersendiri, Serial Monitor 9600 baud. Tombol: `A` buka
solenoid 3 detik, `B` toggle pendingin (batas 16 menit), `C` pendingin 5 detik, `#` ganti halaman LCD.
Upload demo menggantikan firmware utama di board; untuk kembali, build/upload lagi dari folder induk.
Detail dan aturan keselamatan ada di `demo-diaz/README.md`.
