#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Ticker.h>
#include "HardwareConfig.h"
#include "CoolingPolicy.h"
#include "DemoReset.h"
#include "RestartKeys.h"

class Hardware {
  LiquidCrystal_I2C lcd{LCD_ADDRESS,16,2};
  Ticker lockTimer, coolTimer;
  bool lcdOK=false, keypadOK=false, coolingOutput=false;
  bool released=true;
  uint32_t keyAt=0, lcdAt=0, inputAt=0;
  String input;
  RestartKeys restartKeys;
  bool rebootRequested=false;
  DemoReset demoReset;
  DemoReset lcdReset;
  DemoReset coolTestKeys{'*'};
  bool coolTestRequested=false, coolTestRunning=false;
  volatile bool coolTestFinished=false;
  bool resetRequested=false;
  const char* feedback=nullptr;
  uint32_t feedbackAt=0;
  CoolingPolicy policy;
  volatile bool timedOut=false, lockReleased=false;
  bool present(uint8_t addr) {
    Wire.beginTransmission(addr); return Wire.endTransmission()==0;
  }
  void row(uint8_t n, const String& value) {
    String text=value.substring(0,16); while(text.length()<16) text+=' ';
    lcd.setCursor(0,n); lcd.print(text);
  }
public:
  bool takeRebootRequest() {
    bool value=rebootRequested; rebootRequested=false; return value;
  }
  bool takeCoolingTestRequest() {
    bool value=coolTestRequested; coolTestRequested=false; return value;
  }
  bool takeCoolingTestFinished() {
    if(!coolTestFinished) return false;
    coolTestFinished=false; stopCooling(); return true;
  }
  bool startCoolingTest() {
#if HARDWARE_ACTIVE && DEMO_COOLING_TEST
    if(coolingCutoff() || coolTestRunning) return false;
    stopCooling(); coolTestRunning=true; coolingOutput=true;
    coolTimer.once_ms(5000,[this]() {digitalWrite(COOL_GPIO,HIGH); coolTestFinished=true;});
    digitalWrite(COOL_GPIO,LOW);
    return true;
#else
    return false;
#endif
  }
  void restartLCD() {
    // Only I2C/LCD: deliberately do not call begin(), which configures relays.
    Wire.begin(I2C_SDA_GPIO,I2C_SCL_GPIO);
    Wire.setClock(100000);
    lcdOK=present(LCD_ADDRESS);
    if(!lcdOK) {Serial.println(F("LCD not detected at 0x27; check power/I2C")); return;}
    lcd.init(); lcd.backlight(); lcd.clear();
    row(0,"ChillPod"); row(1,"LCD restarted");
    feedback="LCD restarted"; feedbackAt=millis();
    Serial.println(F("LCD restarted at 0x27"));
  }
  bool takeLockoutReset() {
    bool value=resetRequested; resetRequested=false; return value;
  }
  void showPinResult(const char* message) {
    input=""; feedback=message; feedbackAt=millis();
    Serial.println(message); // Never print the entered PIN.
  }
  void begin() {
#if HARDWARE_ACTIVE
    for(uint8_t p : {LOCK_GPIO,COOL_GPIO,RED_GPIO,GREEN_GPIO}) {
      digitalWrite(p,HIGH); pinMode(p,OUTPUT);
    }
    Wire.begin(I2C_SDA_GPIO,I2C_SCL_GPIO);
    Wire.setClock(100000);
    lcdOK=present(LCD_ADDRESS); keypadOK=present(KEYPAD_ADDRESS);
    if(lcdOK) {lcd.init(); lcd.backlight(); row(0,"ChillPod starting");}
    Serial.printf_P(PSTR("LCD: %s | Keypad: %s\n"),lcdOK?"OK":"missing",keypadOK?"OK":"missing");
#endif
#if SIMULATION_MODE && DEMO_LCD_RESET_KEY
    Wire.begin(I2C_SDA_GPIO,I2C_SCL_GPIO);
    Wire.setClock(100000);
    keypadOK=present(KEYPAD_ADDRESS);
    Serial.printf_P(PSTR("LCD demo: keypad 0x20 %s; press # to reset LCD\n"),keypadOK?"OK":"missing");
#endif
  }
  bool unlock() {
#if HARDWARE_ACTIVE
    lockReleased=true; digitalWrite(LOCK_GPIO,LOW);
    // Timer callback does GPIO only, no allocation/network/flash.
    lockTimer.once_ms(5000,[this]() {digitalWrite(LOCK_GPIO,HIGH); lockReleased=false;});
    return true;
#else
    return SIMULATION_MODE;
#endif
  }
  bool isLocked() const {return !lockReleased;}
  bool coolingCutoff() const {return policy.cutoff || timedOut;}
  void reset() {
#if HARDWARE_ACTIVE
    lockTimer.detach(); lockReleased=false; digitalWrite(LOCK_GPIO,HIGH);
    stopCooling(); // Sensor observations are never cleared by reset.
#endif
  }
  void stopCooling() {
#if HARDWARE_ACTIVE
    digitalWrite(COOL_GPIO,HIGH); coolTimer.detach(); coolingOutput=false; policy.on=false;
    coolTestRunning=false; coolTestFinished=false;
#endif
  }
  // Called offline too. Cutoff remains latched until reboot, not a config toggle.
  bool cooling(bool allowed, float t) {
#if HARDWARE_ACTIVE
    if(coolTestFinished) return false; // Timer already switched output OFF.
    if(coolTestRunning) return coolingOutput; // Explicit 5 s demo override.
    if(timedOut) policy.cutoff=true;
    bool next=policy.update(millis(),allowed && COOLING_CONFIGURED,t,
      COOL_TARGET_C,COOL_HYSTERESIS_C,COOL_MIN_C,COOL_MAX_MS);
    if(next && !coolingOutput) {
      coolingOutput=true;
      coolTimer.once_ms(COOL_MAX_MS,[this]() {digitalWrite(COOL_GPIO,HIGH); timedOut=true;});
      digitalWrite(COOL_GPIO,LOW);
    } else if(!next) stopCooling();
    return coolingOutput && !timedOut;
#else
    (void)allowed; (void)t; return false;
#endif
  }
  // PCF8574: P0..P3 rows, P4..P7 columns, one key per press.
  String pollPin(bool allow=true, bool lockedOut=false) {
#if HARDWARE_ACTIVE || (SIMULATION_MODE && DEMO_LCD_RESET_KEY)
    if(!allow) input="";
    if(input.length() && millis()-inputAt>30000) input="";
    if(!keypadOK || millis()-keyAt<30) return "";
    keyAt=millis(); int count=0; char key=0;
    const char keys[]="123A456B789C*0#D";
    for(uint8_t r=0;r<4;++r) {
      Wire.beginTransmission(KEYPAD_ADDRESS); Wire.write(uint8_t(0xFF & ~(1<<r)));
      if(Wire.endTransmission()!=0) {released=false; input=""; restartKeys.clear(); return "";}
      if(Wire.requestFrom(KEYPAD_ADDRESS,uint8_t(1))!=1) {released=false; input=""; restartKeys.clear(); return "";}
      uint8_t bits=Wire.read();
      for(uint8_t c=0;c<4;++c) if(!(bits & (1<<(c+4)))) {key=keys[r*4+c]; ++count;}
    }
    Wire.beginTransmission(KEYPAD_ADDRESS); Wire.write(uint8_t(0xFF)); Wire.endTransmission();
    if(!count) {released=true; return "";}
    if(count!=1) {released=false; input=""; restartKeys.clear(); return "";}
    if(!released) return "";
    released=false; inputAt=millis();
#if SIMULATION_MODE && DEMO_LCD_RESET_KEY
    // Diagnostic only: # never submits a PIN or changes lockout in this mode.
    if(key=='#') restartLCD();
    return "";
#endif
    if(restartKeys.press(key,millis())) {
      input=""; rebootRequested=true; return "";
    }
    bool lcdRestarted=false;
#if DEMO_COOLING_TEST
    if(coolTestKeys.press(key,millis(),true)) {
      input=""; coolTestRequested=true; return "";
    }
#endif
#if DEMO_LCD_TRIPLE_RESET
    if(lcdReset.press(key,millis(),true)) {restartLCD(); lcdRestarted=true;}
#endif
#if DEMO_LOCKOUT_RESET
    if(demoReset.press(key,millis(),lockedOut)) {input=""; resetRequested=true; return "";}
#endif
    if(lcdRestarted) return "";
    if(!allow) return ""; // Still scan releases, so a held key cannot leak in later.
    feedback=nullptr;
    if(key=='*') {if(input.length()) input.remove(input.length()-1);}
    else if(key=='#') {String value=input; input=""; return value;}
    else if(input.length()<10) input+=key;
#endif
    (void)allow;
    (void)lockedOut;
    return "";
  }
  void display(bool connected, bool ready, bool enabled, bool door, bool object,
               float temperature, bool cooler, uint32_t lockoutSeconds=0) {
#if HARDWARE_ACTIVE
    digitalWrite(RED_GPIO,object?LOW:HIGH);
    digitalWrite(GREEN_GPIO,ready && enabled && !object && !lockoutSeconds?LOW:HIGH);
    if(!lcdOK || millis()-lcdAt<500) return;
    lcdAt=millis();
    if(lockoutSeconds) {row(0,"KEYPAD LOCKED"); row(1,String("Retry in ")+lockoutSeconds+"s");}
    else if(feedback && millis()-feedbackAt<3000) {row(0,feedback); row(1," ");}
    else if(input.length()) {row(0,"PIN #=OK *=BACK"); row(1,input);}
    else {
      row(0,String(connected?"NET ":"OFF ")+(isnan(temperature)?"T:--":"T:"+String(temperature,1))+"C");
      row(1,!ready?"WAIT TIME/CONFIG":!enabled?"DISABLED":String(door?"OPEN ":"SHUT ")+(object?"FULL ":"EMPTY ")+(cooler?"COOL":""));
    }
#else
    (void)connected;(void)ready;(void)enabled;(void)door;(void)object;(void)temperature;(void)cooler;(void)lockoutSeconds;
#endif
  }
};
