# ChillPod IoT

Firmware ESP8266 ESP-12E untuk komunikasi dengan backend ChillPod. Implementasi mengacu pada `BE/MQTT.md` v1 dan model pesan backend yang tersedia. **Default adalah simulasi: tidak ada GPIO yang digerakkan dan tidak ada pembacaan sensor asli.** Jangan pasang sebagai pengendali pendingin/kunci produksi sebelum adapter hardware dan pengaman selesai.

## Yang sudah tersedia

- Wi-Fi tanpa loop tunggu tak berujung; mencoba ulang setiap 30 detik.
- MQTT melalui TLS dengan root CA terverifikasi (tidak memakai `setInsecure`). Username/password dan client ID tetap `dev-{locId}`.
- MQTT 3.1.1, sesi persisten, keepalive 30 detik, reconnect backoff 1–30 detik. Broker harus mengizinkan MQTT 3.1.1; BE menggunakan MQTT 5, tetapi topik/payload sama.
- Sinkronisasi NTP sebelum koneksi MQTT/publish dan pemeriksaan waktu PIN/perintah.
- Status online retained, LWT offline retained, heartbeat 5 detik, reading simulasi 5 detik.
- Subscribe command/config/ping; pong langsung dari loop, command-result QoS 1.
- Config retained disimpan LittleFS; revision lebih lama/sama diabaikan. Config lama dimuat sebelum Wi-Fi tersedia.
- Validasi PIN SHA-256(salt bytes + PIN ASCII), 10 karakter `0-9A-D`, batas waktu validFrom inklusif / validTo eksklusif, dan pengikatan box.
- PIN single-use yang sudah dipakai dicatat bersama event sebelum simulasi unlock. PIN asli tidak dicetak ke log.
- Event disimpan dengan ID UUID, timestamp UTC, lalu dikirim FIFO. Maksimum 100; saat penuh event tertua dibuang. Event dihapus setelah publish QoS 1 berhasil; pengiriman ulang mungkin terjadi dan backend perlu deduplikasi.
- Cache 32 hasil command terakhir disimpan di flash; command ID berulang mengirim hasil tersimpan tanpa menjalankan ulang.
- Simulasi unlock 5 detik, activate/deactivate, cooler_off, reset, dan acknowledgement maintenance.

## Setup

1. Buka folder ini sebagai proyek PlatformIO. Target saat ini `esp12e`, **bukan ESP32**. Pastikan board final dengan tim.
2. Salin `include/DeviceConfig.example.h` menjadi `include/DeviceConfig.h`.
3. Isi SSID/password, host broker tanpa `ssl://`, port TLS (umumnya 8883), username/password MQTT, LOCATION_ID dan BOX_ID UUID yang **sudah terdaftar di database BE**. Username harus sesuai ACL broker; umumnya `dev-{LOCATION_ID}`.
4. Ganti isi PEM `MQTT_ROOT_CA` dengan root CA yang benar untuk broker. Jam harus tersinkron agar sertifikat dapat diverifikasi. Jangan menonaktifkan verifikasi TLS untuk mengatasi error.
5. Siapkan partisi LittleFS kosong saat provisioning pertama menggunakan PlatformIO Upload Filesystem Image. Format hanya untuk perangkat baru; format ulang menghapus PIN consumed, config, dan cache. Firmware tidak memformat otomatis saat mount gagal.
6. Build/upload/monitor:

```powershell
pio run -e esp12e
pio run -e esp12e -t upload
pio device monitor -b 115200
```

Jika ingin seluruh cache build tetap dalam folder IoT:

```powershell
$env:PLATFORMIO_CORE_DIR = "$PWD/.pio-core"
pio run -e esp12e
```

Tanpa DeviceConfig.h, contoh kosong dipakai agar source tetap dapat dikompilasi, tetapi perangkat tidak akan tersambung. File lokal DeviceConfig.h diabaikan Git. Kredensial broker/Wi-Fi tidak diperlukan dalam README atau chat.

## Topik

Semua topik memiliki prefix `locker/{LOCATION_ID}/`. Semua payload JSON memiliki `v: 1`; waktu UTC ISO 8601. QoS/retained:

| Suffix | Arah perangkat | QoS | Retained |
|---|---|---|---|
| status | publish | 1 | ya |
| box/{BOX_ID}/reading | publish | 0 | tidak |
| box/{BOX_ID}/event | publish | 1 | tidak |
| command-result | publish | 1 | tidak |
| pong | publish | 1 | tidak |
| command | subscribe | 1 | tidak |
| config | subscribe | 1 | ya |
| ping | subscribe | 1 | tidak |

Reading simulasi mengirim suhu/kelembapan `null`; boolean merupakan state simulasi. Jangan pakai database/lokasi produksi untuk tes karena BE dapat mengubah status booking berdasarkan event tersebut.

## Uji integrasi manual

Gunakan MQTT Explorer atau client broker dengan izin backend untuk publish ke perangkat; jangan ubah ACL perangkat menjadi wildcard.

1. Pastikan status retained online, fw `0.1.0-sim`, boxCount 1 muncul setelah NTP/TLS berhasil.
2. Publish QoS 1 ke `ping`: `{"v":1,"pingId":"11111111-1111-4111-8111-111111111111","ts":"2026-11-02T00:00:00Z"}`. Perangkat harus mengirim pong dengan pingId sama.
3. Kirim config dari backend berisi BOX_ID, flag enabled dan daftar PIN. Periksa `/config.json` tersimpan dengan menguji reboot dan akses PIN saat Wi-Fi putus setelah waktu pernah tersinkron pada boot tersebut.
4. Kirim command dengan commandId UUID baru, BOX_ID benar, type `unlock`, issuedAt waktu sekarang, expiresAt 10 detik setelahnya. Harus mendapat `ok:true` dan reading locked=false sementara, kembali true setelah sekitar 5 detik. Kirim ID sama: hasil sama, unlock tidak diulang.
5. Ulangi dengan expiresAt lampau, UUID box lain, dan type tidak didukung. Error masing-masing `expired`, `unknown_box`, `unsupported`. Versi selain 1/JSON rusak diabaikan.
6. Masukkan perintah Serial (akhiri newline):

```text
pin 01234567AB
door open
object on
door close
door open
object off
door close
```

PIN contoh hanya diterima bila hash/config/waktu cocok. Untuk test vector, salt `00112233445566778899aabbccddeeff` dan PIN `01234567AB` harus menghasilkan `2b3543da626c52601983489d382c0d4c2490312802a20101a2b01459d663732b`.

7. PIN delivery singleUse harus ditolak setelah dipakai, termasuk setelah reboot/config ulang yang masih memuat pinId tersebut.
8. Putus jaringan, buat beberapa event Serial, sambungkan kembali: event dikirim berurutan dengan queued=true. Matikan daya tanpa disconnect: broker mengirim LWT setelah koneksi dianggap hilang.

## Penyimpanan dan batasan yang wajib dipahami

- `/config.json`: konfigurasi terakhir. `/journal.json`: event, consumed PIN, dan hasil command. Penulisan memakai file `.tmp` lalu rename. Tidak ada jaminan transaksi exactly-once antara flash dan aktuator; sebelum aksi cache menyimpan hasil konservatif hardware_fault; sesudah aksi selesai baru diganti hasil aktual. Mati daya di antaranya dapat menghasilkan kegagalan konservatif meski aksi sempat terjadi, tetapi tidak mengulang unlock otomatis.
- Event masuk antrean durable terlebih dahulu; queued merekam apakah MQTT terputus saat event dibuat.
- ESP8266 memiliki RAM terbatas. Buffer penerimaan MQTT 8192 byte, pengiriman 1024 byte; config harus berada di bawah batas paket ini. Antrean 100 event adalah batas jumlah, bukan jaminan muat RAM saat TLS aktif. Uji beban diperlukan; config/journal besar belum cocok untuk produksi. Firmware menolak file tersimpan di atas 12 KiB saat boot.
- Hanya satu box per board. Lokasi dengan beberapa board memerlukan koordinasi client ID/ACL karena kontrak saat ini menganggap satu perangkat per lokasi.
- Inbox delapan slot: pesan tambahan dalam callback saat slot penuh dibuang dengan log. Belum menjamin pemrosesan semua command pada burst; uji satu per satu. Backend harus menangani timeout. QoS 1 menjamin pengantaran MQTT, bukan sukses aksi aplikasi.
- Belum ada sensor, keypad/LCD, relay, kunci, batas suhu, timer thermal cutoff, atau lockout percobaan PIN. Saat SIMULATION_MODE=0 command hardware ditolak `hardware_fault`; reading dummy tidak dipublish. Ini bukan mode hardware siap pakai.
- Activate/deactivate memakai issuedAt dibanding generatedAt config (presisi detik, saat sama pesan terakhir berlaku). Nilai enabled dan timestamp command disimpan di journal; cooler_off disimpan setelah command. Sensor/unlock kembali awal setelah reboot.
- Waktu offline hanya valid setelah NTP berhasil pada boot tersebut. Setelah cold boot tanpa jaringan, PIN tidak diterima sampai waktu tersinkron (belum ada RTC).
- Maintenance hanya acknowledgement. Reset mereset state simulasi, tidak menghapus PIN/config. Tidak ada event thermal_cutoff/keypad_lockout karena backend saat ini juga belum mengenalinya.
- Reconnect Wi-Fi dijadwalkan tanpa busy wait, tetapi TLS/connect/publish QoS1 bersifat sinkron dan dapat menahan loop selama timeout jaringan. Perlu adapter hardware dengan pengaman independen sebelum mengendalikan aktuator fisik.
- Kredensial/config tidak dienkripsi di flash. Jangan menganggap firmware ini melindungi terhadap akses fisik perangkat.

## Struktur source

- `src/main.cpp`: transport MQTT, waktu, penyimpanan, PIN, routing command, dan simulasi.
- `src/wifiConnection/WifiManager.*`: koneksi/retry Wi-Fi.
- `include/DeviceConfig.example.h`: template konfigurasi lokal.
- `platformio.ini`: board/framework dan versi dependency.

## Yang masih dibutuhkan dari pemilik hardware

Board final, jumlah box, daftar komponen, mapping GPIO, polaritas relay/kunci, karakteristik sensor, target/batas suhu, maksimum durasi pendingin, dan aturan lockout. Kredensial/CA broker serta UUID diperlukan untuk uji broker nyata. Backend tidak diubah oleh pekerjaan ini.

## Status verifikasi

Source ditinjau terhadap model pesan BE. Percobaan build gagal sebelum kompilasi karena PlatformIO tidak dapat mengunduh platform espressif8266 (HTTPClientError). Jadi keberhasilan kompilasi belum terverifikasi; uji broker, reboot fisik, dan aktuator belum dilakukan. Jangan menganggap checklist manual di atas sudah lulus.

## Sensor yang sekarang bisa dikonfigurasi

Adapter `include/Sensors.h` menambahkan DHT22 (interval 2,5 detik), magnetic switch (debounce 50 ms, INPUT_PULLUP), dan HC-SR04 (interval 250 ms, timeout echo 25 ms, tiga pembacaan stabil). Semua pin default -1: tidak aktif sampai wiring disepakati. Tambahkan definisi berikut di DeviceConfig.h dengan **nomor GPIO**, bukan angka label D pada board:

```cpp
#define DHT_GPIO -1
#define DOOR_GPIO -1
#define DOOR_OPEN_LEVEL HIGH
#define SONAR_TRIG_GPIO -1
#define SONAR_ECHO_GPIO -1
#define OBJECT_ENTER_CM 10.0f
#define OBJECT_EXIT_CM 13.0f
```

Jarak 10/13 cm hanya default awal, wajib dikalibrasi terhadap ukuran box dan posisi barang; exit harus lebih besar dari enter. Echo hilang tidak dianggap barang hilang. Timeout mempertahankan state terakhir. Nilai DHT gagal dibaca dikirim null. Tidak ada pengukuran yang dikarang untuk suhu. Magnetic switch terhubung sesuai polaritas konfigurasi; konfirmasi sambungan sebelum mengaktifkan input pullup. Pastikan level ECHO HC-SR04 sudah sesuai input ESP8266 sebelum menyambungkannya.

Sensor yang diaktifkan menggantikan state simulasi terkait. Telemetri lengkap masih hanya dikirim dalam SIMULATION_MODE=1 sebab status lock/cooler masih simulasi. Mode ini boleh mengirim suhu asli bersama boolean simulasi: gunakan lokasi pengujian. Sensor polling tetap berjalan offline. Peristiwa sebelum sinkron waktu tidak dikirim. Pembacaan pertama berupa status awal, bukan bukti bahwa transaksi fisik baru terjadi.

Belum ada driver LCD/keypad/PCF8574 karena topologi, alamat I2C dan mapping pin belum diketahui. Relay, fan, solenoid, dan Peltier tetap tidak digerakkan. Daftar komponen belum menentukan pin atau polaritas output. Adapter sensor ini belum terverifikasi melalui kompilasi maupun hardware; hambatan unduhan PlatformIO masih berlaku.

## Pembaruan integrasi BE — 3 November 2026

Kontrak yang sekarang dibaca adalah `BE/MQTT.md`. Versi payload tetap 1. BE sekarang memproses command-result (timeout 10 detik), ping/pong, sampel sensor, perubahan config pada awal/akhir booking, dan stream frontend. IoT tidak perlu memanggil REST atau SSE: cukup MQTT.

Perubahan firmware:

- Status heartbeat dipercepat menjadi 5 detik, termasuk SIMULATION_MODE=0. Ini sengaja lebih sering dari interval 60 detik dalam dokumen kontrak untuk menghindari offline 15 detik ketika reading fisik belum tersedia. Reading simulasi tetap 5 detik. Mode tanpa adapter aktuator tidak mengirim reading boolean palsu.
- Parser UTC sekarang menolak tanggal mustahil, zona selain Z, dan pecahan detik rusak. Config memvalidasi UUID, tipe flag, rentang PIN, salt/hash hex, dan single-use delivery sebelum disimpan.
- Config enabled dan command activate/deactivate dibandingkan berdasarkan generatedAt/issuedAt, bukan semata urutan kedatangan. Timestamp yang sama memakai pesan terakhir; kontrak belum memberi total ordering lintas jenis pesan dengan presisi lebih tinggi.
- Cache command dicatat konservatif sebelum aksi, lalu hasil aktual disimpan setelah aksi. Hasil yang belum diakui broker dicoba ulang, termasuk setelah reboot. Metadata internal delivered tidak masuk payload MQTT. Backend bisa sudah menandai timeout dan mengabaikan hasil terlambat.
- Overflow inbox memicu disconnect/reconnect di loop. Ini mendeteksi hilangnya pesan, **bukan** jaminan broker mengirim ulang pesan yang sudah PUBACK; gunakan timeout BE dan command ID baru untuk tindakan yang memang masih diperlukan.
- File JSON disimpan hanya bila serialize lengkap dan rename berhasil. Ukuran dokumen dibatasi 12 KiB; kegagalan simpan menonaktifkan akses PIN dan pemrosesan aksi sampai reboot/perbaikan penyimpanan. Kapasitas maksimum 100 event tetap berlaku, tetapi batas byte bisa tercapai lebih dahulu dan memerlukan pemulihan operator. Masih perlu pengujian heap/TLS pada perangkat nyata.
- Operasi filesystem dalam kode ini bukan transaksi exactly-once dengan hardware. Jangan menganggap command-result sukses sebagai bukti sensor bahwa kunci fisik terbuka.

### Pengujian lokal tanpa board

Dari folder IoT, jika g++ tersedia:

```powershell
g++ -std=c++11 -Wall -Wextra -Werror -I include test/protocol_test.cpp -o test/protocol_test.exe
./test/protocol_test.exe
python test/test_pin_vector.py
```

Tes C++ menjalankan parser dan pembanding timestamp yang juga dipakai firmware. Test vector Python memeriksa contoh hash kontrak secara independen; itu bukan bukti fungsi SHA di firmware sudah dieksekusi. Keduanya lulus pada pengerjaan ini.

### Smoke test broker (belum dijalankan)

Script `test/broker_smoke.py` memeriksa status online, ping/pong, command expired, unsupported, dan konsistensi hasil command duplikat. Tidak menguji booking REST atau aksi relay. Pakai lokasi khusus pengujian dan firmware simulasi; client test membutuhkan izin publish command/ping dan subscribe status/pong/command-result. Jangan pakai akun perangkat yang ACL-nya lebih sempit.

Install dependensi hanya di folder proyek:

```powershell
python -m pip install --target .test-deps -r test/requirements.txt
$env:PYTHONPATH="$PWD/.test-deps"
# Isi environment lokal: MQTT_HOST, MQTT_PORT, MQTT_USERNAME, MQTT_PASSWORD,
# LOCATION_ID, BOX_ID. Opsional MQTT_CA_FILE untuk CA privat.
python test/broker_smoke.py --run-simulation
```

Jangan commit environment/kredensial. TLS client test memverifikasi sertifikat. Script tidak berjalan tanpa opsi eksplisit tersebut dan menolak firmware yang tidak mengiklankan mode simulasi.

### Uji end-to-end berikutnya dengan tim BE

1. Buat booking dari API BE untuk lokasi/box test; pastikan config retained membawa PIN dan flag yang sesuai.
2. Masukkan PIN dari Serial, lalu simulasi pintu/barang berurutan. Cocokkan status booking dan stream frontend.
3. Gunakan API unlock/cooler-off, cocokkan command-result dan perubahan config. Jangan simpulkan keberhasilan aktuator dari mode simulasi.
4. Putus jaringan, buat event setelah jam tersinkron, sambungkan kembali, lalu cocokkan event replay dan deduplikasi.
5. Uji reboot di tengah command, config rusak, antrean penuh, dan reconnect berulang pada perangkat sebelum mengaktifkan hardware.

Reset API partner BE saat ini menyelesaikan booking di backend, tidak mengirim command reset ke perangkat. Firmware tetap mengenali reset MQTT bila dikirim manual. Event thermal_cutoff/keypad_lockout belum didukung enum BE; tidak ada perubahan BE yang dilakukan di sini.
