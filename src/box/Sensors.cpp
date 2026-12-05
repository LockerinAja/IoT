#include "Sensors.h"

#include "config/AppConfig.h"

using namespace AppConfig;

void Sensors::begin() {
  dht_.begin();
  digitalWrite(PIN_SONAR_TRIG, LOW);
  pinMode(PIN_SONAR_TRIG, OUTPUT);
  pinMode(PIN_SONAR_ECHO, INPUT);
}

void Sensors::tick(uint32_t nowMs) {
  if (nowMs - climateAt_ >= DHT_INTERVAL_MS) {
    climateAt_ = nowMs;
    readClimate();
  }
  if (nowMs - doorAt_ >= REED_INTERVAL_MS) {
    doorAt_ = nowMs;
    readDoor();
  }
  if (nowMs - sonarAt_ >= SONAR_INTERVAL_MS) {
    sonarAt_ = nowMs;
    readObject(nowMs);
  }
}

void Sensors::forget() {
  doorKnown_ = false;
  objectKnown_ = false;
  objectVotes_ = 0;
}

bool Sensors::objectFresh(uint32_t nowMs) const {
  return objectKnown_ && nowMs - objectSeenAt_ < OBJECT_FRESH_MS;
}

void Sensors::readClimate() {
  // DHT gagal -> NAN, dikirim sebagai null dan pendingin otomatis mati.
  temperatureC_ = dht_.readTemperature();
  humidityPct_ = dht_.readHumidity();
}

void Sensors::readDoor() {
  reedRaw_ = analogRead(A0);
  // Magnet dekat (tertutup) menarik A0 ke ~0; di antara dua ambang status lama dipertahankan.
  if (reedRaw_ < REED_CLOSED_BELOW) {
    doorOpen_ = false;
    doorKnown_ = true;
  } else if (reedRaw_ > REED_OPEN_ABOVE) {
    doorOpen_ = true;
    doorKnown_ = true;
  }
}

void Sensors::readObject(uint32_t nowMs) {
  digitalWrite(PIN_SONAR_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_SONAR_TRIG, LOW);
  const unsigned long echoUs = pulseIn(PIN_SONAR_ECHO, HIGH, SONAR_TIMEOUT_US);

  // Tidak ada pantulan / di luar jangkauan bukan berarti box kosong: abaikan pembacaan ini.
  distanceCm_ = echoUs ? echoUs * 0.0343f / 2.0f : NAN;
  if (isnan(distanceCm_) || distanceCm_ < 2 || distanceCm_ > 400) {
    distanceCm_ = NAN;
    objectVotes_ = 0;
    return;
  }

  bool candidate = objectPresent_;
  if (distanceCm_ <= OBJECT_PRESENT_BELOW_CM) candidate = true;
  else if (distanceCm_ >= OBJECT_EMPTY_ABOVE_CM) candidate = false;

  if (candidate != objectCandidate_) {
    objectCandidate_ = candidate;
    objectVotes_ = 1;
  } else if (objectVotes_ < OBJECT_STABLE_READS) {
    ++objectVotes_;
  }

  if (objectVotes_ >= OBJECT_STABLE_READS) {
    objectPresent_ = objectCandidate_;
    objectKnown_ = true;
    objectSeenAt_ = nowMs;
  }
}
