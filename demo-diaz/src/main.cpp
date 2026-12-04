// #include <Arduino.h>
// #include <Wire.h>
// #include <I2CKeyPad.h>

// I2CKeyPad keyPad(0x20);   // ganti sesuai hasil scan

// char keymap[19] = "123A456B789C*0#DNF";  // N = tidak ada tombol, F = error
// char last = 'N';

// void setup() {
//   Serial.begin(9600);
//   Wire.begin(D2, D1);
//   if (!keyPad.begin()) {
//     Serial.println("PCF8574 tidak terdeteksi! Cek kabel/alamat.");
//     while (1) delay(100);
//   }
//   keyPad.loadKeyMap(keymap);
//   Serial.println("Tekan tombol keypad...");
// }

// void loop() {
//   char ch = keyPad.getChar();
//   if (ch != last) {
//     if (ch != 'N' && ch != 'F') {
//       Serial.print("Tombol: ");
//       Serial.println(ch);
//     }
//     last = ch;
//   }
//   delay(20);
// }

// #include <Arduino.h>

// #define TRIG D8
// #define ECHO D5

// void setup() {
//   Serial.begin(9600);
//   pinMode(TRIG, OUTPUT);
//   pinMode(ECHO, INPUT);
//   digitalWrite(TRIG, LOW);
// }

// void loop() {
//   digitalWrite(TRIG, LOW);  delayMicroseconds(2);
//   digitalWrite(TRIG, HIGH); delayMicroseconds(10);
//   digitalWrite(TRIG, LOW);

//   long durasi = pulseIn(ECHO, HIGH, 30000);  // timeout 30 ms (~5 m)
//   if (durasi == 0) {
//     Serial.println("Tidak ada pantulan / di luar jangkauan");
//   } else {
//     float jarak = durasi * 0.0343 / 2;
//     Serial.print("Jarak: "); Serial.print(jarak); Serial.println(" cm");
//   }
//   delay(500);
// }

// #include <Wire.h>
// #include <Arduino.h>
// void setup() {
//   Serial.begin(9600);
//   Wire.begin(D2, D1);
// }
// void loop() {
//   for (byte a = 1; a < 127; a++) {
//     Wire.beginTransmission(a);
//     if (Wire.endTransmission() == 0) {
//       Serial.print("Ketemu: 0x"); Serial.println(a, HEX);
//     }
//   }
//   Serial.println("---");
//   delay(3000);
// }

// #include <Wire.h>
// #include <Arduino.h>
// #include <LiquidCrystal_I2C.h>
// LiquidCrystal_I2C lcd(0x27, 16, 2); // ganti sesuai hasil scan

// void setup() {
//   Wire.begin(D2, D1);
//   lcd.init();
//   lcd.backlight();
//   lcd.setCursor(0, 0); lcd.print("Halo Joko!");
//   lcd.setCursor(0, 1); lcd.print("LCD aman :)");
// }
// void loop() {
//     lcd.backlight();
//   lcd.setCursor(0, 0); lcd.print("Halo Joko!");
//   lcd.setCursor(0, 1); lcd.print("LCD aman :)");
// }

// #include <Arduino.h>
// #include <Wire.h>
// #include <LiquidCrystal_I2C.h>

// LiquidCrystal_I2C lcd(0x27, 16, 2);

// void setup() {
//   // Wire.begin(D2, D1);
//   // lcd.begin(16, 2);
//   lcd.init();
//   lcd.backlight();
//   lcd.clear();
//   lcd.setCursor(0, 0);
//   lcd.print("Halo Joko!");

//   delay(1000);
// }

// void loop() {
//   // lcd.backlight();   delay(1000);
//   // lcd.noBacklight(); delay(1000);
//     lcd.clear();
//   lcd.setCursor(0, 0);
//   lcd.print("Halo Joko!");
//   delay(2000);
// }

  //  #include <Arduino.h>
  //  void setup() {}
  //  void loop() {}

//   #include <Arduino.h>
// #include <Wire.h>
// #include <hd44780.h>
// #include <hd44780ioClass/hd44780_I2Cexp.h>

// hd44780_I2Cexp lcd;   // alamat & susunan pin dideteksi otomatis

// void setup() {
//   Serial.begin(9600);
//   delay(500);
//   Serial.println();
//   Serial.println("Tes LCD dengan hd44780...");

//   Wire.begin(D2, D1);

//   int status = lcd.begin(16, 2);
//   if (status) {
//     Serial.print("LCD error, kode: ");
//     Serial.println(status);
//     hd44780::fatalError(status);   // backlight akan berkedip sesuai kode error
//   }

//   Serial.println("LCD OK");
//   lcd.print("Halo Joko!");
//   lcd.setCursor(0, 1);
//   lcd.print("LCD aman :)");
// }

// void loop() {
//   // tampilkan detik berjalan di pojok kanan bawah
//   lcd.setCursor(12, 1);
//   lcd.print(millis() / 1000);
//   delay(1000);
// }

// #include <Arduino.h>
// #include <Wire.h>

// const uint8_t ADDR = 0x27;

// void tulis(uint8_t v) {
//   Wire.beginTransmission(ADDR);
//   Wire.write(v);
//   Wire.endTransmission();
// }

// void setup() {
//   Serial.begin(9600);
//   Wire.begin(D2, D1);
// }

// void loop() {
//   for (int i = 0; i < 8; i++) {
//     tulis(1 << i);
//     Serial.print(">>> P"); Serial.print(i);
//     Serial.println(" HIGH (lainnya LOW)");
//     delay(6000);
//   }
//   tulis(0x00);
//   Serial.println(">>> Semua LOW");
//   delay(6000);
// }


// #include <Arduino.h>

// #define REED_PIN A0
// const int BATAS_TUTUP = 300;   // di bawah ini = magnet dekat
// const int BATAS_BUKA  = 700;   // di atas ini  = magnet jauh

// bool pintuTertutup = false;

// void setup() {
//   Serial.begin(9600);
//   delay(200);
//   int v = analogRead(REED_PIN);
//   pintuTertutup = (v < 500);
//   Serial.println("Tes reed switch dimulai");
// }

// void loop() {
//   int v = analogRead(REED_PIN);

//   // histeresis: status hanya berubah kalau melewati batas yang jelas
//   if (!pintuTertutup && v < BATAS_TUTUP) pintuTertutup = true;
//   if ( pintuTertutup && v > BATAS_BUKA)  pintuTertutup = false;

//   Serial.print("A0 = ");
//   Serial.print(v);
//   Serial.print("  ->  ");
//   Serial.println(pintuTertutup ? "TERTUTUP (magnet dekat)" : "TERBUKA (magnet jauh)");

//   delay(300);
// }

// #include <Arduino.h>

// #define LED_MERAH  D4   // locker ada isinya
// #define LED_HIJAU  D3   // locker bisa dipakai
// #define LED_KUNING D0   // pendingin menyala

// #define NYALA LOW       // active-LOW
// #define MATI  HIGH

// const uint8_t leds[3]   = {LED_MERAH, LED_HIJAU, LED_KUNING};
// const char*   nama[3]   = {"MERAH (ada isi)", "HIJAU (bisa dipakai)", "KUNING (pendingin)"};

// void semuaMati() { for (int i = 0; i < 3; i++) digitalWrite(leds[i], MATI); }

// void setup() {
//   for (int i = 0; i < 3; i++) {
//     digitalWrite(leds[i], MATI);   // set mati dulu sebelum jadi OUTPUT
//     pinMode(leds[i], OUTPUT);
//   }
//   Serial.begin(9600);
//   delay(200);
//   Serial.println("Tes 3 LED dimulai");
// }

// void loop() {
//   for (int i = 0; i < 3; i++) {
//     semuaMati();
//     digitalWrite(leds[i], NYALA);
//     Serial.print("Nyala: "); Serial.println(nama[i]);
//     delay(1500);
//   }
//   semuaMati();
//   Serial.println("Semua mati");
//   delay(1500);
// }

// #include <Arduino.h>
// #include <Wire.h>
// #include <LiquidCrystal_I2C.h>

// LiquidCrystal_I2C lcd(0x27, 16, 2);   // ganti 0x3F kalau hasil scan 0x3F

// void scanI2C() {
//   Serial.println("Scan I2C:");
//   for (uint8_t a = 1; a < 127; a++) {
//     Wire.beginTransmission(a);
//     if (Wire.endTransmission() == 0) {
//       Serial.print("  ditemukan 0x");
//       Serial.println(a, HEX);
//     }
//   }
// }

// void setup() {
//   Serial.begin(9600);
//   delay(300);
//   Wire.begin(D2, D1);   // SDA, SCL
//   scanI2C();

//   lcd.init();
//   lcd.backlight();
//   lcd.setCursor(0, 0);
//   lcd.print("Halo Joko!");
//   lcd.setCursor(0, 1);
//   lcd.print("LCD I2C OK");
//   Serial.println("Teks dikirim ke LCD");
// }

// void loop() {
//   lcd.setCursor(13, 1);
//   lcd.print((millis() / 1000) % 1000);   // penghitung detik
//   delay(1000);
// }

// #include <Arduino.h>
// #include <DHT.h>

// #define DHT_PIN  D6
// #define DHT_TYPE DHT22

// DHT dht(DHT_PIN, DHT_TYPE);

// void setup() {
//   Serial.begin(9600);
//   delay(200);
//   dht.begin();
//   Serial.println("Tes DHT22 dimulai (tunggu 2 detik)...");
//   delay(2000);                     // DHT22 butuh waktu setelah dinyalakan
// }

// void loop() {
//   float kelembapan = dht.readHumidity();
//   float suhu       = dht.readTemperature();   // Celsius

//   if (isnan(kelembapan) || isnan(suhu)) {
//     Serial.println("Gagal baca DHT22! Cek wiring.");
//   } else {
//     Serial.print("Suhu: ");
//     Serial.print(suhu, 1);
//     Serial.print(" °C   Kelembapan: ");
//     Serial.print(kelembapan, 1);
//     Serial.println(" %");
//   }

//   delay(2500);                     // DHT22 minimal 2 detik antar pembacaan
// }

// #include <Arduino.h>

// #define RELAY_SOLENOID D7
// #define RELAY_ON  LOW
// #define RELAY_OFF HIGH

// void setup() {
//   digitalWrite(RELAY_SOLENOID, RELAY_OFF);  // OFF dulu sebelum jadi OUTPUT
//   pinMode(RELAY_SOLENOID, OUTPUT);
//   Serial.begin(9600);
//   delay(200);
//   Serial.println("Tes relay IN1 (tanpa beban)");
// }

// void loop() {
//   digitalWrite(RELAY_SOLENOID, RELAY_ON);  Serial.println("Relay ON");  delay(2000);
//   digitalWrite(RELAY_SOLENOID, RELAY_OFF); Serial.println("Relay OFF"); delay(2000);
// }

// #include <Arduino.h>
// #include <Wire.h>

// void setup() {
//   Serial.begin(9600);
//   delay(200);
//   Wire.begin(D2, D1);
// }

// void loop() {
//   Serial.println("Scan I2C:");
//   int jumlah = 0;
//   for (uint8_t a = 1; a < 127; a++) {
//     Wire.beginTransmission(a);
//     if (Wire.endTransmission() == 0) {
//       Serial.print("  ditemukan 0x");
//       Serial.println(a, HEX);
//       jumlah++;
//     }
//   }
//   if (jumlah == 0) Serial.println("  TIDAK ADA perangkat");
//   Serial.println();
//   delay(3000);
// }

// #include <Arduino.h>
// #include <Wire.h>
// #include <I2CKeyPad.h>
// #include <LiquidCrystal_I2C.h>
// #include <DHT.h>

// #define RELAY_SOLENOID  D7   // -> IN3
// #define RELAY_PENDINGIN D0   // -> IN1 (peltier) + IN2 (fan) + LED kuning
// #define DHT_PIN         D6
// #define RELAY_ON  LOW
// #define RELAY_OFF HIGH

// const unsigned long LAMA_BUKA   = 3000;     // solenoid 3 detik
// const unsigned long TES_SINGKAT = 5000;     // tombol C: 5 detik
// const unsigned long TES_PANJANG = 960000;   // tombol B: maks 2 menit
// const unsigned long JEDA_DHT    = 2500;     // DHT22 minimal 2 detik
// const unsigned long JEDA_LCD    = 500;

// I2CKeyPad keyPad(0x20);
// LiquidCrystal_I2C lcd(0x27, 16, 2);          // ganti 0x3F jika LCD-mu 0x3F
// DHT dht(DHT_PIN, DHT22);

// char keymap[19] = "123A456B789C*0#DNF";
// char last = 'N';

// bool terbuka = false;          unsigned long tBuka = 0;
// bool pendinginNyala = false;   unsigned long tDingin = 0, batasDingin = 0;
// unsigned long tDHT = 0, tLCD = 0;
// float suhu = NAN, lembap = NAN, suhuAwal = NAN;

// // ---------- pendingin ----------
// void setPendingin(bool nyala, unsigned long batas = 0) {
//   pendinginNyala = nyala;
//   digitalWrite(RELAY_PENDINGIN, nyala ? RELAY_ON : RELAY_OFF);
//   if (nyala) {
//     tDingin = millis();
//     batasDingin = batas;
//     suhuAwal = suhu;                          // simpan suhu saat mulai
//   }
//   Serial.println(nyala ? ">>> Pendingin ON (fan + peltier)" : ">>> Pendingin OFF");
// }

// // ---------- sensor ----------
// void bacaDHT() {
//   float h = dht.readHumidity();
//   float t = dht.readTemperature();
//   if (isnan(h) || isnan(t)) {
//     Serial.println("Gagal baca DHT22!");
//     return;                                    // pakai nilai terakhir
//   }
//   suhu = t;
//   lembap = h;

//   Serial.print("Suhu: ");      Serial.print(suhu, 1);
//   Serial.print(" C | Lembap: "); Serial.print(lembap, 1);
//   Serial.print(" % | Pendingin: ");
//   if (pendinginNyala) {
//     Serial.print("ON ");
//     Serial.print((millis() - tDingin) / 1000);
//     Serial.print(" dtk");
//     if (!isnan(suhuAwal)) {
//       Serial.print(" | Perubahan: ");
//       float d = suhu - suhuAwal;
//       if (d > 0) Serial.print("+");
//       Serial.print(d, 1);
//       Serial.print(" C");
//     }
//   } else {
//     Serial.print("OFF");
//   }
//   Serial.print(" | Kunci: ");
//   Serial.println(terbuka ? "TERBUKA" : "TERKUNCI");
// }

// // ---------- LCD ----------
// void tampilLCD() {
//   // Baris 1: suhu & kelembapan  ->  "T:28.5C H:70%   "
//   lcd.setCursor(0, 0);
//   if (isnan(suhu)) {
//     lcd.print("Baca sensor...  ");
//   } else {
//     lcd.print("T:");  lcd.print(suhu, 1);
//     lcd.print("C H:"); lcd.print(lembap, 0);
//     lcd.print("%     ");
//   }

//   // Baris 2: status  ->  "DGN  45s BUKA   " / "DGN OFF  KUNCI  "
//   char baris[17];
//   if (pendinginNyala)
//     snprintf(baris, sizeof(baris), "DGN %3lus %s",
//              (millis() - tDingin) / 1000, terbuka ? "BUKA   " : "KUNCI  ");
//   else
//     snprintf(baris, sizeof(baris), "DGN OFF  %s", terbuka ? "BUKA   " : "KUNCI  ");
//   lcd.setCursor(0, 1);
//   lcd.print(baris);
// }

// void setup() {
//   digitalWrite(RELAY_SOLENOID, RELAY_OFF);
//   digitalWrite(RELAY_PENDINGIN, RELAY_OFF);
//   pinMode(RELAY_SOLENOID, OUTPUT);
//   pinMode(RELAY_PENDINGIN, OUTPUT);

//   Serial.begin(9600);
//   delay(200);
//   Wire.begin(D2, D1);

//   if (!keyPad.begin()) { Serial.println("PCF8574 tidak terdeteksi!"); while (1) delay(100); }
//   keyPad.loadKeyMap(keymap);

//   lcd.init();
//   lcd.backlight();
//   lcd.clear();
//   lcd.print("Tes pendingin");

//   dht.begin();
//   delay(2000);                                 // DHT22 butuh waktu setelah start
//   bacaDHT();
//   tDHT = millis();

//   Serial.println("A = solenoid 3 dtk | C = pendingin 5 dtk | B = pendingin ON/OFF (maks 2 mnt)");
// }

// void loop() {
//   // --- keypad ---
//   char ch = keyPad.getChar();
//   if (ch != last) {
//     if (ch == 'A' && !terbuka) {
//       digitalWrite(RELAY_SOLENOID, RELAY_ON);
//       terbuka = true; tBuka = millis();
//       Serial.println(">>> Solenoid ON  -> kunci TERBUKA");
//     }
//     if (ch == 'B') setPendingin(!pendinginNyala, TES_PANJANG);
//     if (ch == 'C' && !pendinginNyala) setPendingin(true, TES_SINGKAT);
//     last = ch;
//   }

//   // --- solenoid mati otomatis ---
//   if (terbuka && millis() - tBuka >= LAMA_BUKA) {
//     digitalWrite(RELAY_SOLENOID, RELAY_OFF);
//     terbuka = false;
//     Serial.println(">>> Solenoid OFF -> kunci TERKUNCI");
//   }

//   // --- pendingin mati otomatis (pengaman tes) ---
//   if (pendinginNyala && millis() - tDingin >= batasDingin) {
//     Serial.println(">>> Batas waktu tes tercapai");
//     setPendingin(false);
//   }

//   // --- baca sensor & update LCD ---
//   if (millis() - tDHT >= JEDA_DHT) { tDHT = millis(); bacaDHT(); }
//   if (millis() - tLCD >= JEDA_LCD) { tLCD = millis(); tampilLCD(); }

//   delay(20);
// }

#include <Arduino.h>
#include <Wire.h>
#include <I2CKeyPad.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>

// ===================== PIN =====================
#define RELAY_SOLENOID  D7   // -> IN3
#define RELAY_PENDINGIN D0   // -> IN1 (peltier) + IN2 (fan) + LED kuning
#define LED_MERAH       D4   // locker ada isi       (active-LOW)
#define LED_HIJAU       D3   // locker bisa dipakai  (active-LOW)
#define DHT_PIN         D6
#define TRIG_PIN        D8
#define ECHO_PIN        D5
#define REED_PIN        A0

#define RELAY_ON  LOW
#define RELAY_OFF HIGH
#define LED_NYALA LOW
#define LED_MATI  HIGH

const uint8_t ADDR_KEYPAD = 0x20;
const uint8_t ADDR_LCD    = 0x27;   // ganti 0x3F jika LCD-mu 0x3F

// ================= PENGATURAN ==================
const unsigned long LAMA_BUKA   = 3000;     // solenoid 3 detik
const unsigned long TES_SINGKAT = 5000;     // tombol C: 5 detik
const unsigned long TES_PANJANG = 960000;   // tombol B: maks 16 menit
const unsigned long JEDA_DHT    = 2500;     // DHT22 minimal 2 detik
const unsigned long JEDA_LCD    = 500;
const unsigned long JEDA_JARAK  = 70;       // 1 ukuran HC-SR04 tiap 70 ms
const unsigned long JEDA_REED   = 200;

const float BATAS_ISI_CM = 15.0;  // jarak < ini = ADA ISI (sesuaikan kedalaman locker)
const float SELISIH_ISI  = 3.0;   // histeresis supaya LED tidak berkedip
const int   REED_TUTUP   = 300;   // A0 < ini  = pintu tertutup
const int   REED_BUKA    = 700;   // A0 > ini  = pintu terbuka

// ================== OBJEK ======================
I2CKeyPad keyPad(ADDR_KEYPAD);
LiquidCrystal_I2C lcd(ADDR_LCD, 16, 2);
DHT dht(DHT_PIN, DHT22);

char keymap[19] = "123A456B789C*0#DNF";
char last = 'N';
char tombolTerakhir = '-';
bool keypadOK = false, lcdOK = false;

// ================== STATUS =====================
bool terbuka = false;          unsigned long tBuka = 0;
bool pendinginNyala = false;   unsigned long tDingin = 0, batasDingin = 0;
float suhu = NAN, lembap = NAN, suhuAwal = NAN;

float bufJarak[5] = {-1, -1, -1, -1, -1};
uint8_t idxJarak = 0;
float jarak = -1;
bool adaIsi = false;

int  nilaiReed = 0;
bool pintuTertutup = false;

uint8_t halaman = 0;           // 0 = suhu & pendingin, 1 = locker
unsigned long tDHT = 0, tLCD = 0, tJarak = 0, tReed = 0;

// ================== BANTUAN ====================
bool adaI2C(uint8_t a) {
  Wire.beginTransmission(a);
  return Wire.endTransmission() == 0;
}

void lcdBaris(uint8_t row, const char *teks) {
  if (!lcdOK) return;
  char buf[17];
  snprintf(buf, sizeof(buf), "%-16s", teks);   // isi spasi sampai 16 karakter
  lcd.setCursor(0, row);
  lcd.print(buf);
}

// ================= PENDINGIN ===================
void setPendingin(bool nyala, unsigned long batas = 0) {
  pendinginNyala = nyala;
  digitalWrite(RELAY_PENDINGIN, nyala ? RELAY_ON : RELAY_OFF);
  if (nyala) { tDingin = millis(); batasDingin = batas; suhuAwal = suhu; }
  Serial.println(nyala ? ">>> Pendingin ON (fan + peltier)" : ">>> Pendingin OFF");
}

// ================= HC-SR04 =====================
float ukurSekali() {
  digitalWrite(TRIG_PIN, LOW);  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH); delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long d = pulseIn(ECHO_PIN, HIGH, 30000);
  return d == 0 ? -1 : d * 0.0343 / 2;
}

float median5(const float *a) {
  float h[5];
  for (int i = 0; i < 5; i++) h[i] = a[i];
  for (int i = 0; i < 4; i++)
    for (int j = i + 1; j < 5; j++)
      if (h[j] < h[i]) { float t = h[i]; h[i] = h[j]; h[j] = t; }
  return h[2];
}

void updateJarak() {
  bufJarak[idxJarak] = ukurSekali();
  idxJarak = (idxJarak + 1) % 5;
  jarak = median5(bufJarak);

  bool isiBaru = adaIsi;
  if (jarak > 0 && jarak < BATAS_ISI_CM)                    isiBaru = true;
  else if (jarak < 0 || jarak > BATAS_ISI_CM + SELISIH_ISI) isiBaru = false;

  if (isiBaru != adaIsi) {
    adaIsi = isiBaru;
    Serial.print(">>> Locker ");
    Serial.print(adaIsi ? "ADA ISI" : "KOSONG");
    Serial.print(" (jarak "); Serial.print(jarak, 1); Serial.println(" cm)");
  }
  digitalWrite(LED_MERAH, adaIsi ? LED_NYALA : LED_MATI);
  digitalWrite(LED_HIJAU, adaIsi ? LED_MATI  : LED_NYALA);
}

// ================ REED SWITCH ==================
void updateReed() {
  nilaiReed = analogRead(REED_PIN);
  bool baru = pintuTertutup;
  if (nilaiReed < REED_TUTUP)     baru = true;
  else if (nilaiReed > REED_BUKA) baru = false;

  if (baru != pintuTertutup) {
    pintuTertutup = baru;
    Serial.print(">>> Pintu ");
    Serial.print(pintuTertutup ? "TERTUTUP" : "TERBUKA");
    Serial.print(" (A0 = "); Serial.print(nilaiReed); Serial.println(")");
  }
}

// ================== DHT22 ======================
void bacaDHT() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (isnan(h) || isnan(t)) { Serial.println("!! Gagal baca DHT22"); return; }
  suhu = t; lembap = h;
}

// ============ LAPORAN SERIAL (berkala) =========
void laporSerial() {
  Serial.print("Suhu ");
  if (isnan(suhu)) Serial.print("--"); else Serial.print(suhu, 1);
  Serial.print("C Lembap ");
  if (isnan(lembap)) Serial.print("--"); else Serial.print(lembap, 1);
  Serial.print("% | Jarak ");
  if (jarak < 0) Serial.print("--"); else Serial.print(jarak, 1);
  Serial.print("cm "); Serial.print(adaIsi ? "(ISI)" : "(KOSONG)");
  Serial.print(" | Reed A0="); Serial.print(nilaiReed);
  Serial.print(pintuTertutup ? " TUTUP" : " BUKA");
  Serial.print(" | Dingin ");
  if (pendinginNyala) {
    Serial.print("ON "); Serial.print((millis() - tDingin) / 1000); Serial.print("s");
    if (!isnan(suhuAwal) && !isnan(suhu)) {
      float d = suhu - suhuAwal;
      Serial.print(" ("); if (d > 0) Serial.print("+"); Serial.print(d, 1); Serial.print("C)");
    }
  } else {
    Serial.print("OFF");
  }
  Serial.print(" | Kunci ");
  Serial.println(terbuka ? "BUKA" : "KUNCI");
}

// ==================== LCD ======================
void tampilLCD() {
  if (!lcdOK) return;
  char b[17], s1[8], s2[8];

  if (halaman == 0) {
    // "T:27.5C H: 70%  X"
    if (isnan(suhu)) snprintf(b, sizeof(b), "Baca sensor...");
    else {
      dtostrf(suhu, 4, 1, s1);
      dtostrf(lembap, 3, 0, s2);
      snprintf(b, sizeof(b), "T:%sC H:%s%%", s1, s2);
    }
    lcdBaris(0, b);

    // "DGN  45s KUNCI" / "DGN OFF  BUKA"
    if (pendinginNyala)
      snprintf(b, sizeof(b), "DGN %3lus %s", (millis() - tDingin) / 1000, terbuka ? "BUKA" : "KUNCI");
    else
      snprintf(b, sizeof(b), "DGN OFF  %s", terbuka ? "BUKA" : "KUNCI");
    lcdBaris(1, b);
  } else {
    // "Jarak: 12.3cm  X"
    if (jarak < 0) snprintf(b, sizeof(b), "Jarak: --");
    else { dtostrf(jarak, 5, 1, s1); snprintf(b, sizeof(b), "Jarak:%scm", s1); }
    lcdBaris(0, b);

    // "KOSONG Pintu:TTP"
    snprintf(b, sizeof(b), "%-6s Pintu:%s", adaIsi ? "ISI" : "KOSONG", pintuTertutup ? "TTP" : "BKA");
    lcdBaris(1, b);
  }

  lcd.setCursor(15, 0);          // tombol terakhir di pojok kanan atas
  lcd.print(tombolTerakhir);
}

// ================== KEYPAD =====================
void tanganiTombol(char ch) {
  tombolTerakhir = ch;
  Serial.print("Tombol: "); Serial.println(ch);

  switch (ch) {
    case 'A':
      if (!terbuka) {
        digitalWrite(RELAY_SOLENOID, RELAY_ON);
        terbuka = true; tBuka = millis();
        Serial.println(">>> Solenoid ON  -> kunci TERBUKA");
      }
      break;
    case 'B': setPendingin(!pendinginNyala, TES_PANJANG); break;
    case 'C': if (!pendinginNyala) setPendingin(true, TES_SINGKAT); break;
    case '#':
      halaman = (halaman + 1) % 2;
      if (lcdOK) lcd.clear();
      break;
  }
}

// =================== SETUP =====================
void setup() {
  // semua output ke kondisi aman dulu
  digitalWrite(RELAY_SOLENOID, RELAY_OFF);
  digitalWrite(RELAY_PENDINGIN, RELAY_OFF);
  digitalWrite(LED_MERAH, LED_MATI);
  digitalWrite(LED_HIJAU, LED_MATI);
  pinMode(RELAY_SOLENOID, OUTPUT);
  pinMode(RELAY_PENDINGIN, OUTPUT);
  pinMode(LED_MERAH, OUTPUT);
  pinMode(LED_HIJAU, OUTPUT);
  digitalWrite(TRIG_PIN, LOW);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  Serial.begin(9600);
  delay(300);
  Serial.println();
  Serial.println("========= CEK AWAL SEMUA DEVICE =========");

  // --- I2C ---
  Wire.begin(D2, D1);
  keypadOK = adaI2C(ADDR_KEYPAD);
  lcdOK    = adaI2C(ADDR_LCD);
  Serial.print("Keypad PCF8574 (0x20) : "); Serial.println(keypadOK ? "OK" : "TIDAK TERDETEKSI");
  Serial.print("LCD (0x27)            : "); Serial.println(lcdOK ? "OK" : "TIDAK TERDETEKSI");
  if (keypadOK) { keyPad.begin(); keyPad.loadKeyMap(keymap); }
  if (lcdOK)    { lcd.init(); lcd.backlight(); lcd.clear(); lcdBaris(0, "Cek device..."); }

  // --- LED ---
  Serial.println("LED merah  : nyala 0.7 dtk");
  digitalWrite(LED_MERAH, LED_NYALA); delay(700); digitalWrite(LED_MERAH, LED_MATI);
  Serial.println("LED hijau  : nyala 0.7 dtk");
  digitalWrite(LED_HIJAU, LED_NYALA); delay(700); digitalWrite(LED_HIJAU, LED_MATI);
  Serial.println("LED kuning : dites lewat tombol C (ikut relay pendingin)");

  // --- DHT22 ---
  dht.begin();
  delay(2000);
  bacaDHT();
  Serial.print("DHT22                 : ");
  if (isnan(suhu)) Serial.println("GAGAL");
  else { Serial.print("OK ("); Serial.print(suhu, 1); Serial.println(" C)"); }

  // --- HC-SR04 ---
  for (int i = 0; i < 5; i++) { bufJarak[i] = ukurSekali(); delay(60); }
  jarak = median5(bufJarak);
  Serial.print("HC-SR04               : ");
  if (jarak < 0) Serial.println("TIDAK ADA PANTULAN (cek wiring / arahkan ke benda)");
  else { Serial.print("OK ("); Serial.print(jarak, 1); Serial.println(" cm)"); }

  // --- Reed switch ---
  nilaiReed = analogRead(REED_PIN);
  pintuTertutup = (nilaiReed < 500);
  Serial.print("Reed switch (A0)      : "); Serial.print(nilaiReed);
  Serial.println(pintuTertutup ? " -> TERTUTUP" : " -> TERBUKA");

  Serial.println("=========================================");
  Serial.println("A = solenoid 3 dtk | B = pendingin ON/OFF | C = pendingin 5 dtk | # = ganti layar LCD");
  if (lcdOK) lcd.clear();
}

// ==================== LOOP =====================
void loop() {
  // --- keypad ---
  if (keypadOK) {
    char ch = keyPad.getChar();
    if (ch != last) {
      if (ch != 'N' && ch != 'F') tanganiTombol(ch);
      last = ch;
    }
  }

  // --- solenoid mati otomatis ---
  if (terbuka && millis() - tBuka >= LAMA_BUKA) {
    digitalWrite(RELAY_SOLENOID, RELAY_OFF);
    terbuka = false;
    Serial.println(">>> Solenoid OFF -> kunci TERKUNCI");
  }

  // --- pendingin mati otomatis (pengaman tes) ---
  if (pendinginNyala && millis() - tDingin >= batasDingin) {
    Serial.println(">>> Batas waktu tes tercapai");
    setPendingin(false);
  }

  // --- sensor & tampilan ---
  if (millis() - tJarak >= JEDA_JARAK) { tJarak = millis(); updateJarak(); }
  if (millis() - tReed  >= JEDA_REED)  { tReed  = millis(); updateReed(); }
  if (millis() - tDHT   >= JEDA_DHT)   { tDHT   = millis(); bacaDHT(); laporSerial(); }
  if (millis() - tLCD   >= JEDA_LCD)   { tLCD   = millis(); tampilLCD(); }

  delay(10);
}