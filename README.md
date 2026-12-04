# ChillPod IoT — NodeMCU ESP8266 v3

Firmware MQTT + hardware untuk satu box per lokasi, berdasarkan `BE/MQTT.md` v1 dan wiring yang diberikan pada 21 November 2026. Hanya file di folder IOT yang diubah. File Downloads tidak diubah.

## Firmware 0.4.0: RAM dan reset berulang — 3 Desember 2026

Log terakhir menunjukkan `Unhandled C++ exception: OOM`, diikuti reboot saat handshake TLS. Artinya alokasi RAM gagal; koneksi Wi-Fi yang sudah berhasil tidak menjamin RAM cukup untuk TLS. Perubahan berikut menggantikan penjelasan lama tentang alokasi MQTT dan parking journal di bagian riwayat README.

- Buffer MQTT 4096 byte inbound dan 896 byte outbound baru dibuat **sesudah** handshake TLS selesai. Buffer dibebaskan sebelum reconnect. Ini memisahkan kebutuhan buffer MQTT sekitar 5 KiB dari puncak alokasi handshake; bukan klaim heap bertambah 5 KiB sepanjang operasi.
- Config dan journal yang sudah tersimpan dilepas dari RAM sementara sebelum handshake, lalu dibaca kembali sebelum aplikasi dilanjutkan. Tidak ada penghapusan/format LittleFS. Jika pemulihan gagal, akses dinonaktifkan dan output direset OFF. PIN terpakai, lockout dan antrean event tetap memakai file journal yang sama.
- Teks log konstan disimpan di flash dengan `F`/`PSTR`. Callback MQTT memakai API advanced agar library tidak membuat salinan String topic/payload tambahan. Inbox dibatasi delapan pesan, maksimum payload 4096 byte per pesan dan total 4608 byte; kegagalan alokasi ditangani sebagai overflow/reconnect.
- Serialisasi event tetap langsung dari journal ke buffer bersama 768 byte. Config hasil parsing dipindahkan, bukan disalin. JSON tetap menggunakan pool kecil agar tidak membutuhkan blok kontigu besar.
- TLS session disimpan untuk peluang resumption pada reconnect bila broker mendukung. Validasi sertifikat CA tetap aktif; ukuran record receive TLS standar 16 KiB dipertahankan.

Sebelum handshake, guard mensyaratkan heap >=32000 byte dan blok bebas terbesar >=20000 byte. Sesudah TLS, pembuatan MQTT mensyaratkan heap >=10000 dan blok >=6000. Bila kurang, firmware mencetak `[TLS] deferred: insufficient RAM` atau `[MQTT] deferred`, membersihkan koneksi dan mencoba lagi dengan jeda sampai 30 detik. Kontrol lokal tetap berjalan antara percobaan. Guard adalah batas konservatif untuk menghindari kondisi crash yang terlihat, bukan jaminan semua pola alokasi/config dapat ditampung. Bila deferred terus muncul, kirim nilai heap/largestBlock; jangan menghapus journal untuk memaksa koneksi.

Handshake bersifat sinkron: polling aplikasi dijeda selama proses koneksi. Timer solenoid dan tes pendingin tetap terpisah. Antrean dan config besar masih dapat menghabiskan RAM steady-state; kapasitas file bukan jaminan seluruh isinya muat bersamaan dengan TLS. Angka RAM dari PlatformIO hanya RAM statis, tidak mencakup seluruh alokasi saat berjalan.

Validasi: build penuh environment `nodemcuv2`, pemeriksaan kompilasi source tiga mode, serta tes host guard RAM, serialisasi/pemulihan journal dan termostat. Tes guard menolak dua snapshot heap pada crash pengguna dan kasus fragmentasi. Tes host tidak membuktikan handshake broker atau kestabilan catu daya pada perangkat nyata.

Cara mencoba: tutup Serial Monitor, jalankan PlatformIO **Upload** (otomatis build jika source berubah), lalu buka Monitor 115200. Jangan pilih Upload Filesystem/Erase Flash. Pastikan boot menunjukkan `RAM profile=staged TLS; firmware=0.4.0`, lalu pantau beberapa menit. Hasil yang dicari adalah login/subscriptions OK, config YES, publish berhasil dan tidak ada boot berulang. Kirim log mulai `[TLS]` sampai `[STATUS]` jika deferred, gagal koneksi atau reboot. Perbaikan ini belum di-upload maupun diuji fisik dari sesi pengerjaan ini. Jika yang berkedip hanya relay sementara log tidak reboot, perlu log `[COOL]` untuk membedakannya dari reset MCU.

## Mode operasi

Default **SIMULATION_MODE=1**, HARDWARE_CONFIRMED=0. Tidak ada output relay/LED/I2C hardware yang diaktifkan. Tes Serial tersedia. Untuk perangkat sesuai wiring, salin `include/DeviceConfig.example.h` menjadi `include/DeviceConfig.h`, isi konfigurasi jaringan, lalu set:

```cpp
#define SIMULATION_MODE 0
#define HARDWARE_CONFIRMED 1
```

Jangan mendefinisikan macro dua kali: edit nilai yang ada. Konfigurasi lokal diabaikan Git. Hardware mode mengaktifkan sensor, LCD, keypad, LED, dan solenoid. Pendingin tetap OFF selama COOLING_CONFIGURED=0. Firmware belum diuji di board fisik; tidak ada upload otomatis dalam pekerjaan ini.

## Wiring yang diterapkan

| Komponen | NodeMCU / GPIO | Perilaku |
|---|---|---|
| I2C SDA / SCL | D2 / 4, D1 / 5 | Keypad + LCD, 100 kHz |
| Keypad PCF8574 | 0x20 | R1–R4 P0–P3, C1–C4 P4–P7 |
| LCD 16x2 | 0x27 | Tampilan suhu, jaringan, pintu/isi, PIN terlihat |
| DHT22 | D6 / 12 | Interval 2,5 detik, gagal baca → null di MQTT |
| HC-SR04 Trig / Echo | D8 / 15, D5 / 14 | Echo melalui pembagi tegangan sesuai wiring |
| Reed switch | A0 | Tertutup <300, terbuka >700, debounce 50 ms |
| Solenoid relay IN3 | D7 / 13 | Aktif LOW, unlock 5 detik |
| Peltier IN1 + fan IN2 + LED kuning | D0 / 16 | Satu output aktif LOW; tidak bisa dikontrol terpisah |
| LED merah / hijau | D4 / 2, D3 / 0 | Aktif LOW; isi / siap dipakai dan kosong |

`HardwareConfig.h` menyimpan mapping tetap untuk rangkaian ini. `SensorConfig.h` mendukung override lokal untuk sensor. Simulasi menonaktifkan sensor default; override manual dapat mengaktifkan sensor tertentu. Semua nomor pin konfigurasi berupa GPIO, bukan angka label D. Semua GPIO telah digunakan; tidak ada fan feedback atau sensor posisi baut kunci.

Ikuti hasil wiring untuk pemisahan USB/VIN: cabut jumper VIN dari buck sebelum menghubungkan USB. Saat selesai, cabut USB lalu pasang VIN. Relay output dipasang HIGH sebelum OUTPUT, tetapi firmware tidak menjamin kondisi relay selama reset/boot sebelum setup berjalan. Periksa perilaku boot tanpa beban terlebih dulu. Fan/Peltier berbagi sinyal; software tidak mendeteksi fan macet. Petunjuk ini bukan validasi ulang keselamatan seluruh rangkaian AC/PSU dalam file referensi.

## Keypad, LCD, dan kunci

Keymap `123A456B789C*0#D`. Semua digit dan A–D merupakan karakter PIN. `*` menghapus satu karakter terakhir, `#` mengirim PIN. Maksimum 10 karakter, input hilang setelah 30 detik tanpa tombol. Tahan tombol hanya dihitung sekali sampai dilepas; kombinasi beberapa tombol ditolak. PIN ditampilkan sebagai teks di LCD untuk demo, tetapi tidak dicetak ke log firmware Serial. Shortcut A/B/C untuk membuka relay dari program tes tidak tersedia.

PIN diterima hanya jika waktu tersinkron, box enabled, penyimpanan sehat, boxId cocok, rentang waktu valid, dan hash SHA-256(salt bytes || PIN ASCII) cocok. PIN single-use dicatat sebelum membuka. Solenoid dimatikan otomatis setelah 5 detik sesuai kontrak BE, bukan 3 detik seperti program tes lama. Timer Ticker mematikan GPIO meskipun loop sedang menunggu jaringan; ini tetap memerlukan uji timing/reset nyata. Status locked adalah status output yang diperintahkan, bukan bukti posisi mekanis baut.

LCD menampilkan status jaringan, suhu, pintu, barang, dan pendingin. Saat belum siap tampil WAIT TIME/CONFIG; saat disabled tampil DISABLED. Keypad/LCD diperiksa saat boot; jika tidak terdeteksi, firmware tetap berjalan dan melaporkan ke Serial. Untuk perangkat yang dipasang ulang setelah boot, restart perangkat. LED hijau hanya indikasi lokal, tidak menjamin tidak ada booking lain di masa depan.

## Sensor dan kejadian

Ultrasonik memakai histeresis default masuk <=15 cm, keluar >=18 cm, tiga pembacaan stabil dengan interval 250 ms; timeout 25 ms. Ini berbeda dari median lima pada program tes. Kalibrasikan terhadap jarak box kosong. Echo gagal tidak dianggap barang diambil; state terakhir dipertahankan. Pendinginan berhenti bila pembacaan barang tidak segar selama 2 detik. Pembacaan pintu/isi yang valid pertama dapat menghasilkan event perubahan dari state awal. Jangan gunakan lokasi produksi saat uji awal.

Suhu gagal dibaca menjadi NAN lalu null dalam reading; tidak mempertahankan suhu lama seolah masih segar. Hardware reading dikirim setelah kedua status pintu/isi pernah valid. Status heartbeat tetap setiap 5 detik meski sensor belum siap, sehingga online tidak berarti semua sensor sehat.

## Konfigurasi pendinginan

Pendingin **tidak menyala** sebelum parameter berikut diisi dalam DeviceConfig.h:

```cpp
#define COOLING_CONFIGURED 1
#define COOL_TARGET_C /* suhu target dalam Celsius */
#define COOL_HYSTERESIS_C /* selisih ON positif */
#define COOL_MIN_C /* batas minimum, lebih rendah dari target */
#define COOL_MAX_MS /* batas satu siklus menyala dalam milidetik, >0 */
```

Blok ini skema, bukan kode siap copy sebelum mengganti komentar dengan angka. Tidak ada target suhu tebakan. Angka 16 menit dalam file tes adalah durasi tes; tidak otomatis dijadikan batas produksi.

Syarat ON: izin cooling BE, ada barang dengan sensor segar, pintu tertutup, waktu valid, storage sehat, dan suhu valid. ON saat suhu >=target+histeresis; OFF saat <=target. Fan ikut Peltier. Batas minimum atau batas durasi kontinu memicu cutoff lokal yang terkunci sampai reboot; config/reset MQTT tidak menghapus latch. Timer cadangan mematikan output saat durasi tercapai. DHT gagal, pintu terbuka, izin dicabut, atau sensor barang tidak segar mematikan pendingin. Timer durasi dihitung per siklus ON, bukan akumulasi booking.

Event thermal_cutoff/keypad_lockout belum diterima enum BE, jadi tidak dipublish. Lockout PIN lokal tersedia (lihat bagian berikut). Belum ada RTC: cold boot tanpa NTP tidak menerima PIN. Config cooling yang disimpan tidak membawa waktu akhir booking; saat offline perangkat tidak mengetahui expiry booking secara mandiri. Batas lokal tetap berlaku, tetapi perbaikan kontrak BE diperlukan untuk menjamin penghentian tepat pada akhir booking saat offline.

## Setup, build, upload

1. Buka folder IOT di PlatformIO. Board sekarang `nodemcuv2`, platform espressif8266 4.2.1.
2. Isi DeviceConfig.h: Wi-Fi, host broker tanpa ssl://, port 8883, username/password perangkat, LOCATION_ID dan BOX_ID UUID dari database BE, PEM root CA broker yang valid. Tidak memakai setInsecure.
3. Saat provisioning perangkat baru, siapkan LittleFS lewat Upload Filesystem Image (buat folder data kosong bila diperlukan). Firmware tidak format otomatis; jangan format perangkat yang sudah memiliki consumed PIN/journal.
4. Build dahulu. Aktifkan hardware mode hanya setelah wiring diperiksa. Pendingin tetap disabled sampai parameter diisi.

```powershell
$env:PLATFORMIO_CORE_DIR="$PWD/.pio-core"
pio run -e nodemcuv2
pio run -e nodemcuv2 -t upload
pio device monitor -b 115200
```

Serial firmware ini **115200**, berbeda dari program tes referensi 9600. Jangan gunakan perintah environment esp12e dari dokumentasi lama.

## MQTT dan BE

Prefix `locker/{LOCATION_ID}/`, payload v=1, timestamp UTC Z. MQTT 3.1.1 dengan sesi persisten, keepalive 30 detik, TLS terverifikasi dan backoff 1–30 detik. Broker harus mendukung MQTT 3.1.1 walau BE memakai MQTT 5.

| Suffix | Arah perangkat | QoS | Retained |
|---|---|---|---|
| status | publish | 1 | ya |
| box/{BOX_ID}/reading | publish | 0 | tidak |
| box/{BOX_ID}/event | publish | 1 | tidak |
| command-result / pong | publish | 1 | tidak |
| command / ping | subscribe | 1 | tidak |
| config | subscribe | 1 | ya |

Heartbeat 5 detik (lebih sering dari kontrak 60 detik untuk menghindari offline 15 detik saat reading belum siap), reading 5 detik. Hanya tersambung MQTT setelah jam valid. Client ID dev-{locId}; satu board/box per lokasi dalam implementasi ini.

Command menerima pasangan persis uppercase BE dan lowercase lama: UNLOCK/unlock, ACTIVATE/activate, DEACTIVATE/deactivate, MAINTENANCE_ON/maintenance_on, MAINTENANCE_OFF/maintenance_off, COOLER_OFF/cooler_off, RESET/reset. Bentuk lain unsupported. Type PIN/event tetap lowercase. Command expired ditolak; cache 32 command mencegah unlock diulang. Activate/deactivate dibandingkan issuedAt dengan generatedAt config (presisi detik, timestamp sama mengikuti pesan terakhir).

Maintenance acknowledgement saja. COOLER_OFF langsung mematikan output serta menyimpan suppression. RESET mematikan output kunci/pendingin dan mempertahankan pengamatan sensor fisik; pendingin disuppress. Reset API partner BE sendiri masih hanya force-complete booking, tidak mengirim reset MQTT.

## Storage dan batasan

Config /config.json; event, consumed PIN, cache command dan suppression /journal.json. Penulisan file temp lalu rename; ukuran JSON <=12 KiB, MQTT receive 4096 dan transmit 1024 byte. Maksimum 100 event dapat tercapai lebih dahulu oleh batas byte/RAM ESP8266. Simpan gagal menolak aksi; uji heap/TLS di board diperlukan. Inbox delapan slot, overflow memicu reconnect namun tidak menjamin replay pesan yang sudah diakui MQTT.

Event queued saat offline dikirim FIFO, bisa duplikat. Backend perlu deduplikasi. Cache mencatat hardware_fault konservatif sebelum aksi, diganti hasil aktual setelahnya. Reboot di antara dua simpan bisa memberi kegagalan konservatif walau aksi sudah terjadi. Tidak ada jaminan exactly-once antara flash dan relay. Hasil terlambat bisa diabaikan BE setelah timeout 10 detik. State sensor dan unlock tidak dipulihkan dari RAM setelah reboot; relay mulai OFF. Tidak ada enkripsi flash atau OTA.

## Verifikasi

```powershell
g++ -std=c++11 -Wall -Wextra -Werror -I include test/protocol_test.cpp -o test/protocol_test.exe
./test/protocol_test.exe
g++ -std=c++11 -Wall -Wextra -Werror -I include test/cooling_test.cpp -o test/cooling_test.exe
./test/cooling_test.exe
python test/test_pin_vector.py
```

Tes protocol/time/command, kebijakan termostat (histeresis, sensor gagal, cutoff, timer wrap), dan test vector hash independen lulus. Tes tersebut tidak menggantikan kompilasi firmware atau pengujian fisik.

Smoke broker opsional untuk **mode simulasi**: install `test/requirements.txt` ke `.test-deps`, set PYTHONPATH dan env MQTT_HOST, MQTT_PORT, MQTT_USERNAME, MQTT_PASSWORD, LOCATION_ID, BOX_ID, opsional MQTT_CA_FILE. Jalankan `python test/broker_smoke.py --run-simulation`. Menguji ping/pong, spelling maintenance, expired, unsupported, duplikasi. Butuh akun test dengan ACL sesuai; jangan gunakan lokasi produksi. Script menolak fw yang tidak mengiklankan sim.

Urutan tes perangkat: relay tanpa beban → I2C/keypad/LCD → sensor/pintu/barang → config/PIN dan unlock terotorisasi → perintah BE → offline/reboot → pendingin setelah parameter diputuskan. Cocokkan event dan reading di BE. Belum ada tes hardware/broker nyata yang dijalankan oleh pengerjaan ini.

Percobaan build terbaru untuk nodemcuv2 berhenti sebelum kompilasi: PlatformIO gagal mengunduh espressif8266 dengan HTTPClientError. Kompilasi penuh kedua mode dan tes board masih perlu dilakukan pada lingkungan yang bisa mengunduh dependency. API timer merujuk sumber ESP8266 Arduino: https://github.com/esp8266/Arduino/blob/3.1.2/libraries/Ticker/src/Ticker.h.

## Lockout keypad dan pesan akses — 30 November 2026

Lima pengiriman PIN salah berturut-turut mengunci input lokal selama **180 detik (3 menit)**. Ini nilai awal yang konkret untuk syarat spesifikasi "beberapa menit"; nilai kebijakan ada di `include/PinGuard.h`. Selama terkunci, input dibersihkan, tombol tidak menambah PIN, dan LCD menampilkan KEYPAD LOCKED / Retry in ...s. Percobaan selama lockout tidak memperpanjang deadline. Setelah habis, penghitung kembali nol. PIN benar sebelum batas lima juga mengembalikan penghitung ke nol.

Yang dihitung: input nonkosong yang dikonfirmasi # tetapi panjang/karakternya salah atau tidak cocok dengan PIN aktif box ini (termasuk PIN kedaluwarsa, sudah dipakai atau milik box lain). Menekan # pada input kosong tidak dihitung; * hanya menghapus. Saat disabled, storage gagal, config belum tersedia, atau waktu belum valid, input ditolak tanpa menghitung kegagalan autentikasi. Remote UNLOCK dari aplikasi tidak terkena lockout keypad dan tidak menghapus penghitung atau deadline.

Jumlah kegagalan dan waktu UTC akhir lockout disimpan sebagai `keypad.failures` dan `keypad.until` di journal. Deadline dipulihkan setelah reboot; jangan format LittleFS untuk mengatasi lockout. Setelah cold boot, tunggu NTP sebelum akses lokal tersedia. File journal lama tanpa field keypad tetap didukung, tetapi field keypad baru yang rusak menonaktifkan akses sampai penyimpanan diperbaiki. Tidak ada jaminan bertahan jika flash dihapus manual. Write flash dilakukan per pengiriman PIN salah; saat write gagal, akses ditolak. Unlock tidak dijalankan sampai event PIN dan reset penghitung tersimpan.

LCD memberi ACCESS GRANTED atau ACCESS DENIED selama 3 detik. Status STORAGE ERROR, DISABLED, dan WAIT TIME/CONFIG dipakai bila permintaan tidak dapat diproses. Mengetik lagi mengganti feedback dengan input terlihat. Lockout diprioritaskan di atas feedback/input dan mematikan indikator hijau. Serial mencetak pesan hasil yang sama tanpa PIN. Reset MQTT, config ulang, atau perintah remote tidak menghapus lockout.

Event keypad_lockout belum dipublish karena backend belum mengenalinya; enforcement bekerja lokal, termasuk ketika MQTT putus tetapi jam masih valid. Tidak ada perubahan kontrak atau source BE.

### Tes tanpa perangkat

```powershell
g++ -std=c++11 -Wall -Wextra -Werror -I include test/pin_guard_test.cpp -o test/pin_guard_test.exe
./test/pin_guard_test.exe
```

Tes policy meliputi percobaan 1–5, deadline persis habis, percobaan saat terkunci, reset oleh sukses, pemulihan hitungan/deadline setelah reboot, jam belum diketahui/mundur, dan data tersimpan tidak valid. Lulus pada pengerjaan ini.

`python test/compile_modes.py` memakai compiler dan include path dari hasil PlatformIO sebelumnya (`.pio/build/nodemcuv2/idedata.json`) untuk mengompilasi source firmware aktual dalam mode simulasi dan hardware. File sementara hanya di `.pio/compile-check`; DeviceConfig.h tidak diubah. Kedua mode berhasil dikompilasi setelah pembaruan ini. Pemeriksaan ini **tidak melakukan linking, upload, atau menguji LCD/relay fisik**. Tetap jalankan Build PlatformIO sebelum Upload. Full build yang dilaporkan pengguna sebelumnya dilakukan sebelum perubahan lockout ini.

### Uji integrasi nanti

Setelah waktu, storage, dan config valid serta box enabled, masukkan lima PIN nonkosong yang pasti salah melalui keypad dan # (atau Serial `pin ...` pada simulasi). Empat pertama ACCESS DENIED, yang kelima KEYPAD LOCKED. Coba PIN valid saat terkunci: kunci tidak boleh terbuka. Reboot: deadline masih berlaku setelah NTP. Tunggu 3 menit: PIN valid kembali dapat membuka kunci dan menampilkan ACCESS GRANTED. Pada percobaan terpisah, uji empat PIN salah lalu satu benar, pastikan hitungan kembali nol. Uji remote unlock selama lockout: remote boleh membuka, tetapi keypad tetap terkunci. Jangan memakai PIN pelanggan nyata untuk latihan dan jangan menghapus journal berisi PIN single-use produksi.

## Shortcut reset lockout untuk demo

Saat KEYPAD LOCKED, tekan lalu lepas `#` sebanyak **tiga kali**, dengan jeda antartekanan maksimal 2 detik. Menahan # tidak dihitung tiga kali. Tombol lain memutus urutan. Firmware mereset `keypad.failures` dan `keypad.until` ke nol, menyimpannya di journal, lalu menampilkan LOCKOUT CLEARED. Jika penyimpanan gagal, akses tetap ditolak dengan STORAGE ERROR. Shortcut tidak membuka solenoid; pengguna tetap perlu PIN valid. Syarat config, waktu, dan enabled tidak dilewati.

Shortcut ini sengaja aktif untuk demo (`DEMO_LOCKOUT_RESET=1` di HardwareConfig.h), bukan autentikasi admin: siapa pun yang tahu urutannya dapat menghapus lockout. Untuk menonaktifkannya, tambahkan `#define DEMO_LOCKOUT_RESET 0` di DeviceConfig.h. Durasi lockout normal tetap **3 menit**, bukan 5 menit; shortcut mengakhirinya langsung tanpa menunggu. Shortcut tersedia lewat keypad fisik saat hardware mode aktif, bukan perintah Serial.

Tes: `g++ -std=c++11 -Wall -Wextra -Werror -I include test/demo_reset_test.cpp -o test/demo_reset_test.exe`, lalu jalankan exe. Mencakup tiga tekanan, urutan terputus, timeout, kondisi tidak locked, reset penghitung/deadline, dan millis wrap.

## Inisialisasi ulang LCD melalui Serial

Perintah `lcd reset` di Serial Monitor 115200 baud, diakhiri newline, tersedia pada kedua mode. Perintah hanya menginisialisasi I2C D2/D1 dan LCD alamat 0x27, membersihkan layar dan menampilkan ChillPod / LCD restarted. Tidak memanggil setup relay, tidak membuka kunci, dan tidak menyalakan pendingin. Jika LCD tidak merespons alamat 0x27, Serial melaporkan LCD not detected; periksa daya dan jalur I2C. Di simulasi tampilan tersebut menetap; pada hardware mode tampilan status normal kembali setelah pesan singkat. Ini reinitialisasi software, bukan pemutusan daya. Perlu Build dan Upload firmware baru sebelum perintah dapat dipakai. Kompilasi source kedua mode lulus; reset LCD fisik belum diuji.

Serial Monitor sekarang memakai monitor_echo=yes, monitor_eol=LF, dan filter send_on_enter. Tutup monitor lama dengan Ctrl+C lalu buka ulang agar pengaturan berlaku; tidak perlu build/upload untuk perubahan monitor ini. Ketik lcd reset lalu Enter. Instruksi Ctrl+T lalu L sebelumnya keliru: shortcut tersebut tidak mengaktifkan filter send_on_enter. Echo menampilkan input yang diketik pada layar laptop, jadi jangan gunakan perintah pin dengan PIN sensitif ketika berbagi layar/log.

## Sementara: tombol # reset LCD dalam simulasi

`DEMO_LCD_RESET_KEY=1` sekarang mengaktifkan I2C/keypad fisik saja saat SIMULATION_MODE=1. Tekan-lepas # untuk memanggil restartLCD(), walaupun belum ada Wi-Fi/config/PIN. Relay dan pendingin tidak diinisialisasi oleh mode diagnostik ini. Tampilan ChillPod / LCD restarted menetap di LCD. Pesan boot: LCD demo: keypad 0x20 OK; press # to reset LCD. Bila keypad missing, cek suplai PCF8574/alamat/wiring lalu restart board setelah diperbaiki. LCD tetap perlu suplai 5V dari buck sesuai wiring, dengan VIN buck dilepas selama USB terpasang. Software tidak dapat mereset LCD yang belum diberi daya.

Selama diagnostik simulasi ini aktif, tombol fisik selain # diabaikan dan # tidak mengirim PIN atau menghapus lockout. Simulasi PIN lewat Serial masih tersedia. Hardware mode normal tidak terpengaruh: # konfirmasi PIN dan ### reset lockout tetap seperti sebelumnya. Tambahkan `#define DEMO_LCD_RESET_KEY 0` di DeviceConfig.h untuk kembali ke simulasi tanpa keypad/I2C. Bagian mode simulasi di atas harus dibaca dengan pengecualian diagnostik LCD ini. Source kedua mode berhasil dikompilasi; perilaku fisik tombol/LCD belum diverifikasi. Build dan Upload ulang diperlukan.

## Diagnosis koneksi lewat Serial

Firmware menampilkan [BOOT] mode/storage/reset reason dan [STATUS] setiap 5 detik: wifi (kode WL_* ESP8266), time OK/WAIT, mqtt ONLINE/OFFLINE, storage dan config. Saat Wi-Fi tersambung, IP lokal dicetak. [MQTT] menunjukkan percobaan TLS, hasil login, subscribe atau kode error/CONNACK/TLS. [CONFIG] menunjukkan config berhasil disimpan tanpa mencetak hash/PIN/kredensial. Log ini tidak membuktikan izin publish aplikasi atau konfirmasi penerimaan BE; dashboard EMQX dan data BE tetap perlu diperiksa. Build/Upload terbaru diperlukan. Kompilasi source kedua mode lulus; koneksi board nyata masih menunggu hasil Serial pengguna.

## Hotspot berulang status 1 / 7

WiFiManager sekarang melakukan scan asinkron saat mulai dan retry setelah 30 detik tanpa koneksi. Nama hotspot yang dikonfigurasi dicetak dalam tanda kurung siku (password tidak dicetak). Hanya detail jaringan yang cocok yang dicetak: target FOUND, channel, RSSI dan jenis enkripsi. target NOT FOUND menunjukkan nama yang dicari belum terlihat dalam hasil scan, bukan diagnosis password salah. Firmware tetap mencoba join untuk mendukung SSID tersembunyi. Status dan reason callback membantu diagnosis; reason 8 dapat berasal dari disconnect yang sengaja dilakukan sebelum scan retry. Auto reconnect SDK dinonaktifkan agar tidak berlomba dengan scan; retry dikelola oleh firmware. Hotspot 2.4 GHz harus tetap aktif, memiliki slot client kosong dan nama cocok persis. Kompilasi source main serta WiFiManager lulus pada kedua mode; hasil koneksi fisik perlu dilihat melalui log setelah Build/Upload.

## Percobaan TLS setelah Wi-Fi berhasil

Receive buffer MQTT diturunkan menjadi 4096 byte untuk menghemat 4 KiB RAM bagi TLS. Konfigurasi satu box harus muat dalam paket MQTT <4096 byte termasuk topik/header; daftar PIN yang terlalu besar perlu dibahas dengan tim BE. Verifikasi CA tetap aktif dan receive buffer TLS tetap ukuran kompatibel bawaan, tidak diperkecil tanpa dukungan fragmentasi broker. Timeout handshake dinaikkan dari 5 menjadi 15 detik mengikuti kebutuhan ESP8266. Setelah gagal, transport.stop() membebaskan resource sebelum retry; log menampilkan heap dan largestBlock sebelum/sesudahnya. Ini mitigasi tekanan memori dan timeout, bukan bukti penyebab -3 atau jaminan koneksi broker berhasil. Kompilasi source kedua mode lulus; hasil koneksi masih perlu log dari board setelah Build/Upload.

## MQTT ONLINE tetapi aplikasi Offline

[STATUS] mqtt=ONLINE menunjukkan koneksi broker, bukan penerimaan BE. Firmware sekarang memeriksa overflow JsonDocument, keberhasilan reserve/serialize payload, dan hasil publish. JSON yang tidak lengkap tidak dikirim. [PUB] topic=status atau box/.../reading menampilkan SENT/FAILED, QoS, byte dan error; JSON allocation failed menampilkan heap/largestBlock. SENT berarti library berhasil mengirim (atau mendapat PUBACK untuk QoS1), bukan jaminan handler BE menerima dan menerapkan pesan. ACL Publish/Subscribe, kecocokan ID dan koneksi backend tetap perlu diperiksa. Config hasil deserialize dipindahkan ke config aktif dengan move agar tidak membuat salinan alokasi tambahan. Kompilasi kedua mode lulus; cek log fisik [PUB] berikutnya untuk membedakan masalah memori/pengiriman dengan BE/FE.

## Pengaktifan hardware nyata — 3 Desember 2026

Konfigurasi lokal `include/DeviceConfig.h` pada laptop ini telah diubah menjadi SIMULATION_MODE=0 dan HARDWARE_CONFIRMED=1. Nilai Wi-Fi/MQTT dipertahankan; COOLING_CONFIGURED tetap 0. File ini diabaikan Git; template contoh tetap default simulasi agar checkout baru tidak otomatis menggerakkan aktuator.

Setelah Build dan Upload ulang, [BOOT] harus menunjukkan mode=hardware. LCD/keypad I2C diinisialisasi, sensor DHT22 D6, reed A0, serta HC-SR04 D8/D5 aktif. Masukkan PIN booking aktif dengan keypad, tekan # untuk konfirmasi; * membersihkan. ACCESS GRANTED mengaktifkan relay solenoid D7 LOW selama 5 detik, lalu timer mematikan relay. Status locked mencerminkan output kontrol, belum bukti posisi baut mekanis.

Buka/tutup pintu dan dekatkan/jauhkan magnet menghasilkan door_opened/door_closed sesuai pembacaan A0 (di bawah 300 tutup, di atas 700 buka). Barang masuk/keluar dideteksi HC-SR04 dengan default <=15 cm masuk / >=18 cm keluar, tiga bacaan stabil. Nilai awal A0 di antara ambang tidak lagi menghentikan pembacaan sensor lain. Log [SENSOR] setiap 5 detik menunjukkan reed mentah, pintu, jarak dan object; UNKNOWN berarti sensor belum mendapat bacaan valid. Echo gagal tidak otomatis dianggap box kosong; status terakhir dipertahankan dan fresh=0 menunjukkan data jarak tidak segar.

Perintah Serial pin/door/object simulasi tidak berlaku di mode hardware; gunakan alat fisik. Shortcut # untuk reset LCD hanya untuk simulasi: di hardware # adalah konfirmasi PIN. Perintah Serial lcd reset tetap tersedia. ### selama lockout tetap menghapus lockout demo, tanpa membuka solenoid. Mode hardware ini tidak mengaktifkan pendingin sebelum parameter diputuskan.

Langkah tes setelah upload: pastikan log mode=hardware, keypad/LCD OK, config=YES dan enabled=1; ketik PIN booking aktif; cek ACCESS GRANTED dan kunci membuka 5 detik. Lalu buka/tutup pintu dan masukkan/keluarkan barang, cocokkan [SENSOR], [PUB], serta status aplikasi. Pastikan objek berada dalam area ukur sensor dan jangan menutupi transduser terlalu dekat (<2 cm). Kalibrasi ambang terhadap box nyata. Beri daya komponen sesuai wiring; selama USB tersambung jumper VIN buck tetap dilepas. Source main dan WiFiManager kedua mode berhasil dikompilasi, tetapi perlu Build penuh dan Upload oleh pengguna; belum ada validasi gerak solenoid atau sensor fisik dari pengerjaan ini. Investigasi status Offline di BE/FE tetap perlu hasil [PUB], tidak dianggap otomatis selesai oleh pengaktifan mode hardware.

## Diagnosis hotspot yang menghilang

Setiap scan sekarang menampilkan [SCAN] name, panjang nama, channel dan RSSI untuk jaringan yang terlihat oleh ESP8266. Nama jaringan sekitar bukan password, tetapi boleh disamarkan saat membagikan log. Jika SSID target ditemukan lebih dari sekali, firmware memilih hasil terkuat dan menghubungkan dengan channel/BSSID dari scan tersebut; MAC tidak di-hardcode, dipilih ulang pada retry. Jika tidak ditemukan, koneksi normal tetap dicoba agar hidden SSID masih dapat bergabung. Ini tidak memberi kemampuan 5 GHz pada ESP8266 dan bukan jaminan hotspot tersedia. Kompilasi source main/WiFiManager kedua mode lulus; perlu Build/Upload dan log fisik untuk menentukan penyebab jaringan tidak terlihat.

## Tes pembanding Wi-Fi saja

Screenshot hotspot 3 Desember sudah menunjukkan Vin, 2.4 GHz, power saving OFF; kredensial lokal cocok. Karena masalah muncul saat mode hardware, konfigurasi lokal sementara WIFI_DIAGNOSTIC_ONLY=1 untuk mengisolasi aktivitas sensor/I2C dari scan dan join. Ini hipotesis uji, bukan penetapan sebab. Mode ini menahan relay/LED OFF, tidak melakukan polling sensor, keypad, Serial command, atau koneksi MQTT. Config/journal tidak dihapus. Hotspot/kredensial tetap. Boot menampilkan [WIFI-ONLY]; tunggu scan lalu kirim hasil. Box di BE akan tetap Offline selama tes karena mode ini sengaja tidak publish heartbeat. Setelah uji, set WIFI_DIAGNOSTIC_ONLY=0 dan Build/Upload untuk kembali ke hardware normal. Tetap ikuti wiring daya dan jangan mengubah kabel saat diberi daya. Source tes wifi-only serta dua mode normal diperiksa melalui test/compile_modes.py; belum ada upload otomatis.

## Kembali ke hardware setelah tes Wi-Fi saja

Tes fisik pengguna membuktikan wifi-only dapat scan Vin dan bergabung. Ini mengarah pada aktivitas hardware sebagai faktor yang perlu diisolasi, belum membuktikan DHT atau HC-SR04 sebagai penyebab tunggal. WIFI_DIAGNOSTIC_ONLY lokal sudah dikembalikan ke 0. Saat scan aktif dan selama maksimum 10 detik fase join, firmware menunda polling DHT/sonar, keypad dan refresh LCD. Reed analog tetap dipolling. Setelah Wi-Fi terhubung, semuanya kembali berjalan normal. Jika hotspot tetap gagal, kontrol lokal kembali dipolling setelah jendela join, lalu dijeda pada scan/retry berikutnya. Timer solenoid tetap terpisah dari polling; pendingin berhenti bila reading barang tidak segar. Jeda ini dapat melewatkan input/perubahan hardware yang sangat singkat saat reconnect; jangan menganggap offline events lengkap untuk setiap transient. Ini mitigasi untuk pengujian hardware, bukan klaim masalah Wi-Fi telah selesai.

Hardware mode sekarang mendukung tekan-lepas # tiga kali (maksimal 2 detik antar-tekan) untuk reinitialisasi LCD. Satu # tetap konfirmasi PIN. Saat lockout, urutan yang sama sekaligus menghapus lockout demo. Ini tidak membuka solenoid langsung. Default DEMO_LCD_TRIPLE_RESET=1; set 0 di DeviceConfig.h untuk menonaktifkan shortcut LCD. Pada simulasi diagnostik LCD yang lama, satu # tetap reset LCD seperti sebelumnya. Update firmware butuh Build/Upload. Pemeriksaan kompilasi tiga mode dan tes logika urutan/reset lockout lulus; tes Wi-Fi dengan hardware setelah penjadwalan ini masih perlu dilakukan pada board.

## Koreksi ADC reed yang terlalu sering

Ditemukan bahwa Sensors.tick sebelumnya tetap memanggil analogRead(A0) setiap loop (~1 ms), termasuk saat DHT/sonar dijeda. ESP8266 Core memperingatkan analogRead terlalu sering dapat mengganggu Wi-Fi: https://arduino-esp8266.readthedocs.io/en/stable/reference.html#analog-input . Reed sekarang dipolling setiap 100 ms dan ADC dijeda selama scan/join. Dengan debounce 50 ms dan interval sampel ini, perubahan pintu umumnya dikonfirmasi pada sampel berikutnya (~100–200 ms). Ini memperbaiki bug nyata di penjadwalan, tetapi koneksi fisik setelah patch masih perlu diuji. Pernyataan sebelumnya bahwa reed selalu tetap dipolling saat fase radio kini digantikan koreksi ini.

Tes regresi mengeksekusi Sensors.h aktual memakai stub Arduino/DHT (bukan mengukur hardware): g++ -std=c++11 -Wall -Wextra -Werror -I test/sensor_stubs -I include test/sensor_timing_test.cpp -o test/sensor_timing_test.exe . Jalankan exe. Memverifikasi batas jumlah analogRead, buka/tutup, nol pembacaan saat scan, dan resume tanpa burst. Tes lulus, dan pemeriksaan kompilasi tiga mode juga lulus. Hanya folder IOT diubah; kredensial/hotspot tidak diubah.

## Event kehabisan RAM dan aktivasi pendingin 20/22°C

Log overflow=1, heap sekitar 2 KiB dan largestBlock <1 KiB menunjukkan salinan JSON event tidak dapat dialokasikan. flushEvents sekarang menserialisasi view const dari event dalam journal langsung, tanpa JsonDocument salinan. Buffer serialisasi outbound tetap 768 byte (payload maksimum 767 byte), jadi tidak perlu alokasi String untuk payload. Dokumen JSON di main menggunakan pool 32 slot (256 byte pada ESP8266) dibanding 128 slot/1024 byte, agar kebutuhan blok kontigu lebih kecil. Inbox melepaskan kapasitas String payload setelah parsing. Event tetap di antrean sampai publish QoS1 berhasil; jangan hapus journal untuk mengatasi antrean. Penghematan ini bukan jaminan RAM cukup untuk config/journal tanpa batas.

Tes `test/json_event_test.cpp` memakai ArduinoJson aktual: alokasi baru sengaja ditolak, salinan event gagal seperti bug lama, tetapi serialisasi view event ke buffer tetap berhasil dan event tidak dihapus. Compile dengan g++ -std=c++11 -Wall -Wextra -Werror -I .pio/libdeps/nodemcuv2/ArduinoJson/src test/json_event_test.cpp -o test/json_event_test.exe, lalu jalankan exe. Tes lulus. Source tiga mode juga berhasil dikompilasi; cek heap/[PUB] pada alat setelah upload untuk membuktikan perbaikan saat TLS aktif.

Konfigurasi lokal sekarang COOLING_CONFIGURED=1, COOL_TARGET_C=20.0f dan COOL_HYSTERESIS_C=2.0f, sesuai permintaan: mulai ON pada suhu >=22°C, tetap ON antara 20–22°C bila sebelumnya ON, lalu OFF pada suhu <=20°C. Bila sebelumnya OFF, tetap OFF antara 20–22°C. Template contoh tetap disabled. Tambahan batas lokal sementara: minimum 5°C dan maksimum ON kontinu 960000 ms/16 menit, mengacu durasi tes demo. Batas minimum/durasi bukan nilai produksi terkalibrasi dan dapat disesuaikan setelah hasil tes; cutoff mengunci OFF sampai reboot. Sensor gagal mematikan pendingin.

Pendingin baru diizinkan bila config BE cooling=true (booking Cooling aktif), barang terdeteksi dengan data segar, pintu tertutup, waktu valid, storage sehat dan tidak disuppress. D0 mengendalikan Peltier dan fan bersamaan; tidak ada sensor putaran fan. Suhu diukur DHT22, bukan disimulasikan pada hardware mode. Tidak ada pengaktifan paksa melalui tombol A/B/C. Uji dengan heatsink/fan dan rangkaian daya siap; monitor suhu serta putaran fan selama tes. Build dan Upload firmware baru diperlukan. Mode hardware tetap aktif; kredensial tidak diubah.

## Penyesuaian handshake TLS, PIN terlihat, dan backspace

Wi-Fi tersambung/time OK tetapi MQTT error -3 berarti koneksi transport/TLS belum berhasil; tidak sama dengan penolakan password/ACL. Memori sebelum handshake yang turun dibanding percobaan sukses adalah kandidat penyebab, bukan diagnosis pasti. Firmware sekarang melepaskan journal dari RAM saja selama handshake bila storage sehat dan file journal tersedia. Seluruh mutasi journal disimpan sebelum batas loop tersebut. Sesudah handshake berhasil/gagal, file dimuat kembali sebelum pemrosesan aplikasi dilanjutkan. Tidak ada polling keypad/sensor selama pemanggilan handshake sinkron. Jika restore gagal, akses dinonaktifkan dan output direset OFF. Tidak ada format/hapus file. Config tetap di RAM. Ini membantu peak RAM handshake, tetapi RAM steady-state saat TLS aktif tetap harus dipantau dan ukuran antrean/config tetap terbatas.

Tes host JSON mencakup pemulihan event, used PIN, lockout, dan cache command dari snapshot setelah clear RAM. Tes lulus; ini bukan tes pemadaman daya/LittleFS di board. Pemeriksaan source tiga mode lulus. [BOOT] reset info kini dicetak untuk membantu mendiagnosis reset Exception yang muncul pada log pengguna; penyebab exception sebelumnya belum diketahui. Kirim log reset lengkap jika berulang.

Sesuai permintaan demo, LCD sekarang memperlihatkan karakter PIN yang diketik. `*` menghapus satu karakter terakhir (backspace), tidak menghapus seluruh input; saat kosong tidak melakukan apa-apa. # tetap konfirmasi dan ### tetap reset LCD/lockout demo seperti sebelumnya. Mengubah tampilan PIN tidak mengubah validasi, hash, masa berlaku, atau izin membuka solenoid. Perubahan ini menggantikan penjelasan lama tentang PIN disamarkan dan * clear-all. PIN tidak dicetak oleh log firmware, namun terlihat bagi orang yang melihat LCD. Build/Upload diperlukan; uji koneksi fisik dan UI menunggu hasil perangkat.

## Pendingin tidak menyala walau barang/pintu/suhu sesuai

Log [COOL] pada hardware mode menampilkan configured (parameter lokal diaktifkan), config (izin cooling BE), suppressed (cooler_off/reset lokal), cutoff (minimum/durasi latch), suhu DHT saat ini, output yang diminta, dan level GPIO D0. D0 LOW adalah perintah ON untuk wiring aktif-LOW; tidak membuktikan kontak relay atau fan berputar. Pada kondisi suhu >=22, barang PRESENT fresh, pintu CLOSED, waktu/storage sehat, configured=1 dan config=1, output tetap OFF jika suppression/cutoff aktif atau parameter tidak valid. Jangan menyimpulkan masalah wiring sebelum flags ini diperiksa. BE memberi cooling=false untuk booking bukan Cooling, belum mulai/sudah habis, cooler_suppressed=true atau status di luar booked/in_use/delivered. Log ini menambah observabilitas saja, tidak mengubah aturan pendingin. Kompilasi source tiga mode lulus; perlu Build/Upload lalu log fisik.

## Demo fan + Peltier 5 detik: ***

Pada hardware mode, tekan-lepas * tiga kali, maksimal 2 detik antar-tekanan. Satu/dua * tetap backspace; tekanan ketiga membuang sisa input PIN dan meminta tes. Lampu kuning, relay fan dan Peltier di D0 aktif LOW bersama selama 5000 ms, kemudian timer Ticker mengembalikan D0 HIGH. Menahan satu tombol bukan tiga tekanan. Menekan *** lagi ketika tes masih berjalan tidak memperpanjang timer.

Tes ini sengaja bypass booking, keberadaan barang, pintu dan termostat 20/22 sebagai override demo yang diminta pengguna. Storage harus sehat, hardware mode aktif, dan cutoff yang sudah terkunci tidak boleh aktif. LCD menampilkan COOL TEST 5s lalu COOL TEST OFF. COOL TEST DENIED berarti mode tidak sesuai, cutoff aktif, atau tes masih berjalan. Perintah remote COOLER_OFF/reset dapat menghentikan tes lebih awal. Tidak ada PIN/admin authentication untuk shortcut demo ini; set DEMO_COOLING_TEST=0 di DeviceConfig.h untuk menonaktifkannya.

Sebelum mulai tes, suppression disimpan di journal agar kontrol otomatis booking tidak langsung menyalakan pendingin lagi setelah timer selesai. Suppression dilepas ketika barang dikeluarkan atau flag cooling berubah melalui config. Shortcut tetap dapat dipakai lagi untuk tes 5 detik berikutnya. Tidak mengubah booking/cooler_suppressed di database BE, hanya kontrol lokal. Gunakan fan/heatsink dan daya sesuai wiring; timer software bukan sensor putaran fan. Perubahan hanya IOT. Tes urutan tombol */# dan kompilasi tiga mode lulus; durasi/relay fisik belum diverifikasi oleh pengerjaan ini. Build/Upload ulang diperlukan.

## Firmware 0.4.1: MQTT tertahan sesudah TLS

Log pengguna menunjukkan handshake berhasil, tetapi guard menunda pembuatan MQTT. Log lama belum menunjukkan apakah heap total atau fragmentasi yang gagal, jadi penyebab batas spesifik belum dapat dipastikan. Firmware kini mencetak `[TLS] connected; heap=... largestBlock=...` sebelum pemeriksaan MQTT.

Guard MQTT mempertahankan heap minimum 10000 byte, tetapi batas blok kontigu dikoreksi dari 6000 menjadi 4352 byte: alokasi terbesarnya receive 4096 + terminator, sedangkan transmit 896 dialokasikan terpisah. Ini menggantikan angka 6000 pada bagian versi sebelumnya. Tes mencakup blok 5000 yang sekarang diizinkan serta blok 4096 yang tetap ditolak.

Sebelum koneksi TLS pertama per boot, firmware melakukan probe MFLN 4096 memakai API ESP8266 Core. Hanya jika broker mengiklankan dukungan, buffer receive diatur 4096 dibanding 16384: pengurangan kapasitas buffer 12288 byte. Jika probe gagal/tidak didukung, receive tetap 16384 dan guard tetap aktif. Ukuran transmit TLS tetap 512. Probe bukan autentikasi: koneksi sesungguhnya tetap memvalidasi sertifikat CA dan hostname. Dukungan broker ini belum dibuktikan pada perangkat; log MFLN akan memperlihatkan hasilnya. Tidak ada pengurangan batas payload config MQTT.

Setelah Upload, cek boot firmware=0.4.1, hasil MFLN, heap/largestBlock setelah TLS, login dan subscriptions. Jika masih deferred, kirim baris-baris itu; jangan turunkan guard atau hapus journal. Perubahan ini belum membuktikan kestabilan fisik atau menyelesaikan perbedaan kontrol fan/Peltier dengan demo Diaz. Tidak ada perubahan wiring atau file di luar IOT.

## Restart RAM lewat keypad: 123#

Pada mode hardware, tekan-lepas 1, 2, 3, lalu #. Ini shortcut demo untuk restart seluruh ESP8266: output solenoid dan pendingin dimatikan terlebih dahulu, kemudian ESP.restart dipanggil. RAM volatile diinisialisasi ulang saat boot; ini bukan factory reset atau penghapusan LittleFS. Wi-Fi/MQTT config, journal event, PIN terpakai dan lockout yang tersimpan tetap dipertahankan. Koneksi MQTT akan terputus sementara lalu firmware mencoba terhubung kembali. Pendingin dapat menyala lagi setelah boot bila semua syarat otomatis terpenuhi. Cutoff pendingin yang hanya tersimpan di RAM juga kembali ke kondisi awal setelah reboot.

Shortcut dipindai meski PIN biasa sedang disabled, waktu belum sinkron, MQTT offline, atau lockout aktif. Polling keypad tetap dijeda saat scan/join Wi-Fi dan handshake sinkron; jika tidak merespons, tunggu fase itu selesai lalu ulangi. Bila MCU benar-benar hang, shortcut software tidak dapat diproses: gunakan tombol reset fisik. Restart tidak menghilangkan penyebab kebutuhan RAM berlebih, sehingga kondisi deferred bisa kembali.

123 adalah kode yang dicadangkan untuk restart, tidak divalidasi sebagai PIN booking dan tidak membuka solenoid. Tidak ada autentikasi admin untuk shortcut demo ini. Urutan harus berupa seluruh input 123; 9123# tidak memicu restart. * tetap backspace dan input kedaluwarsa setelah 30 detik tanpa tekanan. Setiap tombol harus dilepas sebelum tekanan berikutnya. Log keberhasilan: `[RESTART] keypad 123#; outputs OFF; restarting ESP`, diikuti log BOOT. Tes host test/restart_keys_test.cpp mencakup urutan tepat, prefix tambahan, backspace, timeout dan pembatalan saat error input. Build/Upload sekali diperlukan untuk menambahkan fitur; restart selanjutnya cukup dari keypad. Pengujian keypad/restart fisik menunggu perangkat.
