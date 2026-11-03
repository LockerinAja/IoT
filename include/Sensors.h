#pragma once
#include <Arduino.h>
#include <DHT.h>
#include "SensorConfig.h"

// Read-only sensor adapter. Never drives relay/lock/Peltier.
class Sensors {
  DHT dht{DHT_GPIO < 0 ? 0 : DHT_GPIO, DHT22};
  uint32_t climateAt=0, sonarAt=0, doorAt=0;
  bool doorCandidate=false, initialDoor=true;
  uint8_t objectVotes=0;
  bool objectCandidate=false;
public:
  float temperature=NAN, humidity=NAN, distance=NAN;
  bool door=false, object=false;
  bool doorValid=false, objectValid=false;
  void begin() {
    if(DHT_GPIO>=0) dht.begin();
    if(DOOR_GPIO>=0) pinMode(DOOR_GPIO,INPUT_PULLUP);
    if(SONAR_TRIG_GPIO>=0 && SONAR_ECHO_GPIO>=0) {
      pinMode(SONAR_TRIG_GPIO,OUTPUT); digitalWrite(SONAR_TRIG_GPIO,LOW);
      pinMode(SONAR_ECHO_GPIO,INPUT);
    }
  }
  void tick() {
    uint32_t now=millis();
    if(DHT_GPIO>=0 && now-climateAt>=2500) {
      climateAt=now; temperature=dht.readTemperature(); humidity=dht.readHumidity();
    }
    if(DOOR_GPIO>=0) {
      bool raw=digitalRead(DOOR_GPIO)==DOOR_OPEN_LEVEL;
      if(initialDoor || raw!=doorCandidate) {initialDoor=false; doorCandidate=raw; doorAt=now;}
      if(now-doorAt>=50) {door=doorCandidate; doorValid=true;}
    }
    if(SONAR_TRIG_GPIO>=0 && SONAR_ECHO_GPIO>=0 && now-sonarAt>=250) {
      sonarAt=now;
      digitalWrite(SONAR_TRIG_GPIO,HIGH); delayMicroseconds(10); digitalWrite(SONAR_TRIG_GPIO,LOW);
      unsigned long us=pulseIn(SONAR_ECHO_GPIO,HIGH,25000);
      if(!us) {distance=NAN; objectVotes=0; return;} // Missing echo is not an empty box.
      distance=us*0.0343f/2.0f;
      if(distance<2 || distance>400) {distance=NAN; objectVotes=0; return;}
      bool candidate=object;
      if(distance<=OBJECT_ENTER_CM) candidate=true;
      else if(distance>=OBJECT_EXIT_CM) candidate=false;
      if(candidate!=objectCandidate) {objectCandidate=candidate; objectVotes=1;}
      else if(objectVotes<3) ++objectVotes;
      if(objectVotes>=3) {object=candidate; objectValid=true;}
    }
  }
};
