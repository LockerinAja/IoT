# Changelog

## 1.0.2 — 5 Desember 2026

- Perbaikan: config `cooling` OFF lalu ON lagi tidak menyalakan cooler bila suhu di antara 15 dan 20 °C
  (tertahan histeresis termostat). Sekarang perubahan `false`→`true` memulai siklus baru: cooler nyala sampai
  ≤ 15 °C, lalu termostat 20/15 berjalan biasa.
- Log `[CONFIG] diabaikan` saat config datang dengan revisi yang tidak lebih baru.

## 1.0.1 — 5 Desember 2026

- Pendingin hanya dikendalikan flag `cooling` di config BE: `false` mematikan cooler seketika, `true` mengizinkan.
  Cooler juga hanya boleh jalan bila ada booking berjalan (customer PIN berlaku sekarang).
  Termostat 20/15 °C dan syarat barang/pintu tidak berubah.
- Command `cooler_off` dan status "suppressed" dihapus. Command itu kini dibalas `ok:false, error:unsupported`.
- Format `/state.bin` berubah (STA2): hitungan lockout dan daftar PIN sekali pakai yang terpakai ter-reset sekali
  setelah update.
- Log `[COOL]` menampilkan `booking=`.

## 1.0.0 — 4 Desember 2026 (refactor)

Penulisan ulang modular untuk mengatasi restart karena kehabisan RAM saat Wi-Fi putus-sambung.

- Kode dipecah ke `config/ net/ protocol/ storage/ box/ ui/ app/ demo/`. `main.cpp` hanya merangkai modul.
- Memori:
  - Client MQTT dialokasikan sekali.
  - Buffer TLS 4 KB (MFLN).
  - Config, state, event, dan cache command berukuran tetap. Event dan config disimpan di flash, bukan JSON di RAM.
  - Trik melepas journal sebelum handshake dan guard `MemoryBudget` dihapus.
- Disesuaikan dengan MQTT.md v1:
  - Status dikirim tiap 60 detik (sebelumnya 5 detik).
  - Event baru `thermal_cutoff` dan `keypad_lockout`.
  - Command `reset` melanjutkan kontrol normal (tidak lagi men-suppress pendingin).
  - Sesi MQTT persisten.
- Pendingin: ON 20 °C, OFF 15 °C. Cutoff `too_cold` ≤ 5 °C. Cutoff `run_too_long` bila suhu turun < 1 °C dalam
  10 menit selama masih di atas 20 °C. Cutoff dilepas saat barang diambil, flag cooling berubah, atau reset
  (sebelumnya terkunci sampai reboot).
- Relay: OFF = pin mengambang, siap untuk VCC sinyal relay 5V.
- Peltier dan fan di relay 2 saja (D0).
- Dihapus: mode simulasi, `WIFI_DIAGNOSTIC_ONLY`, perintah Serial simulasi, scan Wi-Fi manual (diganti
  auto-reconnect SDK).
- Shortcut demo dipindah ke `demo/` dan mati secara default (`ENABLE_DEMO_SHORTCUTS 0`).
- Tes host baru (`test/host_tests.cpp`, 87 pemeriksaan). Tes lama untuk modul yang dihapus ikut dihapus.
- Format file flash baru: `/state.bin`, `/events.bin`, `/commands.bin`. `/config.json` tetap dipakai. File lama
  `/journal.json` tidak dibaca lagi, jadi antrean event lama yang belum terkirim tidak ikut terkirim.

## 0.4.x — November–Desember 2026

Versi monolitik sebelumnya (`main.cpp` + header di `include/`): mode simulasi/hardware, journal JSON, guard RAM
sebelum TLS, shortcut demo `123#` / `###` / `***`, dan berbagai diagnosis Wi-Fi/TLS. Detailnya ada di riwayat git
(README lama).
