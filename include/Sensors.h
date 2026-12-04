#pragma once
#include <Arduino.h>
#include <DHT.h>
#include "SensorConfig.h"

// Read-only sensor adapter. Never drives relay/lock/Peltier.
class Sensors {
  DHT dht{DHT_GPIO < 0 ? 0 : DHT_GPIO, DHT22};
  uint32_t climateAt=0, sonarAt=0, doorAt=0, objectAt=0, reedAt=0;
  bool doorCandidate=false, initialDoor=true;
  uint8_t objectVotes=0;
  bool objectCandidate=false;
public:
  float temperature=NAN, humidity=NAN, distance=NAN;
  int reedRaw=-1;
  bool door=false, object=false;
  bool doorValid=false, objectValid=false;
  bool objectFresh() const {return objectValid && millis()-objectAt<2000;}
  void begin() {
    if(DHT_GPIO>=0) dht.begin();
    if(DOOR_GPIO>=0) pinMode(DOOR_GPIO,INPUT_PULLUP);
    if(SONAR_TRIG_GPIO>=0 && SONAR_ECHO_GPIO>=0) {
      digitalWrite(SONAR_TRIG_GPIO,LOW); pinMode(SONAR_TRIG_GPIO,OUTPUT);
      pinMode(SONAR_ECHO_GPIO,INPUT);
    }
  }
  void tick(bool allowTimingSensitive=true) {
    uint32_t now=millis();
    if(allowTimingSensitive && DHT_GPIO>=0 && now-climateAt>=2500) {
      climateAt=now; temperature=dht.readTemperature(); humidity=dht.readHumidity();
    }
    // Frequent ESP8266 ADC calls interfere with Wi-Fi. Sample at 10 Hz only,
    // and leave ADC idle during radio scan/join just like the other sensors.
    if((DOOR_GPIO>=0 || DOOR_ANALOG) && (!DOOR_ANALOG || allowTimingSensitive) && now-reedAt>=100) {
      reedAt=now;
      bool raw=doorCandidate;
      bool known=true;
      if(DOOR_ANALOG) {
        reedRaw=analogRead(A0);
        if(reedRaw<300) raw=false;
        else if(reedRaw>700) raw=true;
        else if(initialDoor) known=false;
      }
      else raw=digitalRead(DOOR_GPIO)==DOOR_OPEN_LEVEL;
      // An ambiguous initial reed value must not block DHT/ultrasonic polling.
      if(known) {
        if(initialDoor || raw!=doorCandidate) {initialDoor=false; doorCandidate=raw; doorAt=now;}
        if(now-doorAt>=50) {door=doorCandidate; doorValid=true;}
      }
    }
    if(allowTimingSensitive && SONAR_TRIG_GPIO>=0 && SONAR_ECHO_GPIO>=0 && now-sonarAt>=250) {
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
      if(objectVotes>=3) {object=candidate; objectValid=true; objectAt=now;}
    }
  }
};
