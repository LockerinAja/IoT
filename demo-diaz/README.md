# Demo hardware Diaz

Salinan persis main.cpp di root ChillPod, dibuat sebagai proyek PlatformIO terpisah. Firmware MQTT di IOT/src tidak diganti. Upload demo akan mengganti program yang berjalan pada ESP8266; source di komputer tetap ada. Belum dilakukan build/upload oleh pengerjaan ini.

1. Sesuai dokumentasi wiring, matikan PSU dan lepas jumper VIN dari buck sebelum menghubungkan USB. Jangan hubungkan VIN buck dan USB bersamaan.
2. VS Code: File > Open Folder > pilih folder IOT/demo-diaz ini (yang berisi platformio.ini).
3. Pastikan extension PlatformIO terpasang, lalu jalankan PlatformIO: Build. Tunggu framework dan library selesai diunduh. Jika gagal, salin pesan error; jangan upload sebelum build berhasil.
4. Jalankan PlatformIO: Upload. Pilih port CH340 yang benar bila diminta.
5. Buka PlatformIO: Serial Monitor, 9600 baud. Tekan reset board untuk melihat laporan CEK AWAL.
6. Tes LCD, keypad, dan sensor dahulu. Untuk menghidupkan perangkat yang mengambil daya buck, ikuti prosedur daya pada wiring asli: jumper VIN tetap lepas selama USB terhubung. Jangan mengubah rangkaian ketika masih diberi daya.

Tombol A: buka solenoid 3 detik. C: fan + Peltier 5 detik. B: toggle pendingin, batas 16 menit. #: ganti halaman LCD. Tes C hanya setelah fan/heatsink dan rangkaian daya siap; tombol C langsung mengaktifkan relay, tidak memeriksa PIN atau suhu. Mulai dari pemeriksaan tanpa beban sebelum menyalakan aktuator. Jangan tinggalkan tes pendinginan tanpa pengawasan.

Demo tidak membutuhkan Wi-Fi, broker, DeviceConfig.h, atau booking BE. Semua perilaku berasal dari source Diaz; tidak dilakukan pengubahan logika. Library I2CKeyPad mengikuti nama dependency dokumen wiring (belum dipin ke versi yang diketahui pernah dipakai Diaz).

Untuk kembali ke firmware integrasi: buka folder IOT induk, build/upload dari situ. Source demo tetap berada di folder ini.
