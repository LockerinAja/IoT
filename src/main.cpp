#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <WiFiClientSecureBearSSL.h>
#include <LittleFS.h>
#include <MQTT.h>
// Smaller allocation chunks avoid demanding a contiguous 1 KiB block per JSON.
#define ARDUINOJSON_POOL_CAPACITY 32
#include <ArduinoJson.h>
#include <time.h>
#include <utility>
#include <memory>
#include <new>
#include <bearssl/bearssl.h>
#include "wifiConnection/WifiManager.h"
#if __has_include("DeviceConfig.h")
#include "DeviceConfig.h"
#else
#include "DeviceConfig.example.h"
#endif

#include "Sensors.h"
#include "Hardware.h"
static Hardware hardware;
#include "Protocol.h"
#include "PinGuard.h"
#include "MemoryBudget.h"
static PinGuard pinGuard;
static Sensors sensors;
// One board owns one box. Hardware outputs require explicit local configuration.
static BearSSL::WiFiClientSecure transport;
// Allocate MQTT buffers only after the TLS handshake has released its temporaries.
static std::unique_ptr<MQTTClient> mqtt;
static BearSSL::Session tlsSession;
static bool fragmentProbed=false, smallTlsRecords=false;
bool brokerConnected() {return mqtt && mqtt->connected();}
static JsonDocument config, journal;
static String root;
static bool fsReady = false, enabled = false, cooling = false;
static bool objectPresent = false, doorOpen = false, locked = true, coolerOn = false;
static bool suppressed = false;
static uint32_t unlockAt = 0, retryAt = 0, retryDelay = 1000;
static uint32_t statusAt = 0, readingAt = 0;
static uint64_t revision = 0;
static int64_t enabledAt = 0;
static bool inboxOverflow = false;
static String serialLine;

bool synced() { return time(nullptr) >= 1700000000; }
String timestamp() {
  time_t now = time(nullptr); struct tm t; gmtime_r(&now, &t);
  char value[25]; strftime(value, sizeof(value), "%Y-%m-%dT%H:%M:%SZ", &t);
  return String(value);
}
// Strict UTC seconds, also accepts fractional seconds used by backend Instant.
time_t parseTime(const char* value) {
  return static_cast<time_t>(Protocol::utc(value));
}
bool uuid(const String& s) {
  if (s.length() != 36) return false;
  for (int i=0; i<36; ++i) {
    if (i==8 || i==13 || i==18 || i==23) { if(s[i]!='-') return false; }
    else if (!isxdigit(s[i])) return false;
  }
  return true;
}
String newId() {
  uint8_t b[16]; for (auto &v : b) v = (uint8_t)os_random();
  b[6]=(b[6]&15)|64; b[8]=(b[8]&63)|128;
  char s[37]; snprintf(s,sizeof(s),"%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
    b[0],b[1],b[2],b[3],b[4],b[5],b[6],b[7],b[8],b[9],b[10],b[11],b[12],b[13],b[14],b[15]); return s;
}
bool save(const char* path, JsonDocument& doc) {
  if (!fsReady) return false;
  String temp = String(path)+".tmp";
  File f=LittleFS.open(temp,"w"); if(!f) {fsReady=false; enabled=false; return false;}
  const size_t expected=measureJson(doc);
  if(doc.overflowed() || expected>12288) {f.close(); fsReady=false; enabled=false; return false;}
  size_t n=serializeJson(doc,f); f.flush(); f.close();
  bool ok=n==expected && LittleFS.rename(temp,path);
  if(!ok) { fsReady=false; enabled=false; }
  return ok;
}
bool load(const char* path, JsonDocument& doc) {
  File f=LittleFS.open(path,"r"); if(!f) return false;
  if(f.size()>12288) {f.close(); return false;}
  auto err=deserializeJson(doc,f); f.close(); return !err;
}
bool publishValue(const String& suffix, JsonVariantConst value, bool retained=false, int qos=1, bool overflow=false) {
  if(!brokerConnected() || !synced()) return false;
  static uint32_t lastFailure=0;
  // Shared buffer, loop context only. Avoid allocating a String per message.
  static char payload[768];
  const size_t expected=measureJson(value);
  bool encoded=!overflow && expected<sizeof(payload);
  if(encoded) encoded=serializeJson(value,payload,sizeof(payload))==expected;
  if(!encoded) {
    if(!lastFailure || millis()-lastFailure>=5000) {
      lastFailure=millis();
      Serial.printf_P(PSTR("[PUB] JSON allocation failed topic=%s overflow=%d heap=%u largestBlock=%u\n"),
        suffix.c_str(),overflow,ESP.getFreeHeap(),ESP.getMaxFreeBlockSize());
    }
    return false; // Never send incomplete JSON to BE.
  }
  bool ok=mqtt->publish(root+suffix,payload,retained,qos);
  if(suffix=="status" || suffix.endsWith("/reading") || (!ok && (!lastFailure || millis()-lastFailure>=5000))) {
    if(!ok) lastFailure=millis();
    Serial.printf_P(PSTR("[PUB] topic=%s result=%s qos=%d bytes=%u error=%d\n"),
      suffix.c_str(),ok?"SENT":"FAILED",qos,unsigned(expected),int(mqtt->lastError()));
  }
  return ok;
}
bool publish(const String& suffix, JsonDocument& doc, bool retained=false, int qos=1) {
  return publishValue(suffix,doc.as<JsonVariantConst>(),retained,qos,doc.overflowed());
}
void applyFlags() {
  cooling=false;
  int64_t generated=Protocol::utc(config["generatedAt"] | "");
  for(JsonObject b: config["box"].as<JsonArray>()) if(b["boxId"] == BOX_ID) {
    if(Protocol::newer(generated,enabledAt)) {enabled=b["enabled"] | false; enabledAt=generated;}
    cooling=b["cooling"] | false;
  }
}
void flushEvents() {
  JsonArray q=journal["events"].as<JsonArray>();
  // Run outside the MQTT callback: QoS 1 publishing waits for PUBACK.
  if(q.size() && brokerConnected()) {
    if(publishValue(String("box/")+BOX_ID+"/event",q[0].as<JsonVariantConst>())) {
      q.remove(0); save("/journal.json",journal);
    }
  }
}
bool event(const char* type, const char* pinId=nullptr, const char* pinType=nullptr) {
  if(!synced() || !fsReady) return false;
  JsonArray q=journal["events"].as<JsonArray>();
  if(q.size()>=100) q.remove(0);
  JsonObject e=q.add<JsonObject>(); e["v"]=1; e["eventId"]=newId();
  e["ts"]=timestamp(); e["type"]=type; e["queued"]=!brokerConnected();
  if(pinId) {e["data"]["pinId"]=pinId; e["data"]["pinType"]=pinType;}
  journal["suppressed"]=suppressed;
  return save("/journal.json",journal);
}
String hashPin(const char* salt, const String& pin) {
  if(!salt || strlen(salt)!=32) return "";
  uint8_t bytes[16], digest[32];
  for(int i=0;i<16;i++) {
    if(!isxdigit(salt[i*2]) || !isxdigit(salt[i*2+1])) return "";
    char pair[3]={salt[i*2],salt[i*2+1],0}; bytes[i]=strtoul(pair,nullptr,16);
  }
  br_sha256_context ctx; br_sha256_init(&ctx); br_sha256_update(&ctx,bytes,16);
  br_sha256_update(&ctx,pin.c_str(),pin.length()); br_sha256_out(&ctx,digest);
  char hex[65]; for(int i=0;i<32;i++) snprintf(hex+i*2,3,"%02x",digest[i]); return hex;
}
bool savePinGuard() {
  journal["keypad"]["failures"]=pinGuard.failures;
  journal["keypad"]["until"]=pinGuard.until;
  if(save("/journal.json",journal)) return true;
  fsReady=false; enabled=false;
  hardware.showPinResult("STORAGE ERROR"); return false;
}
void rejectPin() {
  pinGuard.reject(static_cast<int64_t>(time(nullptr)));
  if(!savePinGuard()) return;
  hardware.showPinResult(pinGuard.blocked(time(nullptr)) ? "KEYPAD LOCKED" : "ACCESS DENIED");
}
void enterPin(const String& value) {
  if(!fsReady) {hardware.showPinResult("STORAGE ERROR"); return;}
  if(!synced() || !revision) {hardware.showPinResult("WAIT TIME/CONFIG"); return;}
  if(pinGuard.blocked(time(nullptr))) {hardware.showPinResult("KEYPAD LOCKED"); return;}
  if(!enabled) {hardware.showPinResult("DISABLED"); return;}
  if(!SIMULATION_MODE && !HARDWARE_ACTIVE) {hardware.showPinResult("HARDWARE OFF"); return;}
  if(value.length()!=10) {rejectPin(); return;}
  for(char c:value) if(!((c>='0'&&c<='9')||(c>='A'&&c<='D'))) {rejectPin(); return;}
  for(JsonObject p:config["pin"].as<JsonArray>()) {
    const char* id=p["pinId"] | "";
    if(p["boxId"] != BOX_ID || journal["used"][id].as<bool>()) continue;
    time_t now=time(nullptr);
    if(now<parseTime(p["validFrom"]) || now>=parseTime(p["validTo"])) continue;
    String expected=p["hash"] | "";
    if(expected.length()!=64 || hashPin(p["salt"],value)!=expected) continue;
    if(p["singleUse"] | false) journal["used"][id]=true;
    // Persist consumed flag and event together before releasing simulated lock.
    pinGuard.success();
    journal["keypad"]["failures"]=pinGuard.failures;
    journal["keypad"]["until"]=pinGuard.until;
    if(!event("pin_used",id,p["type"] | "customer")) {
      fsReady=false; enabled=false; hardware.showPinResult("STORAGE ERROR"); return;
    }
    hardware.unlock(); locked=false; unlockAt=millis()+5000;
    hardware.showPinResult("ACCESS GRANTED"); return;
  }
  rejectPin();
}

// Inbound work is deferred to loop: never publish recursively from callback.
struct Inbound { String topic, payload; };
static Inbound inbox[8];
static uint8_t inboxHead=0, inboxCount=0;
void receive(MQTTClient*, char topic[], char payload[], int length) {
  size_t queued=0;
  for(uint8_t i=0;i<8;++i) queued+=inbox[i].payload.length();
  if(length<0 || length>4096 || queued+size_t(length)>4608 || inboxCount>=8) {inboxOverflow=true; return;}
  uint8_t slot=(inboxHead+inboxCount)%8;
  if(!inbox[slot].payload.reserve(size_t(length)+1)) {inboxOverflow=true; return;}
  inbox[slot].topic=topic;
  if(inbox[slot].topic!=topic || !inbox[slot].payload.concat(payload,length)) {
    inbox[slot].topic=String(); inbox[slot].payload=String(); inboxOverflow=true; return;
  }
  ++inboxCount;
}
void processMessage() {
  if(!inboxCount) return;
  JsonDocument d; auto err=deserializeJson(d,inbox[inboxHead].payload);
  String topic=std::move(inbox[inboxHead].topic);
  inbox[inboxHead].payload=String(); // Release capacity held by a large config message.
  inboxHead=(inboxHead+1)%8; --inboxCount;
  if(err || d["v"].as<int>()!=1) return;
  if(topic==root+"config") {
    if(!d["revision"].is<uint64_t>() || !d["box"].is<JsonArray>() || !d["pin"].is<JsonArray>()) return;
    uint64_t incoming=d["revision"]; if(incoming<=revision) return;
    bool found=false; for(JsonObject b:d["box"].as<JsonArray>()) if(b["boxId"]==BOX_ID) found=true;
    if(!found || !Protocol::utc(d["generatedAt"] | "")) return;
    for(JsonObject b:d["box"].as<JsonArray>())
      if(!uuid(b["boxId"] | "") || !b["enabled"].is<bool>() || !b["cooling"].is<bool>()) return;
    for(JsonObject p:d["pin"].as<JsonArray>()) {
      int64_t from=Protocol::utc(p["validFrom"] | ""), to=Protocol::utc(p["validTo"] | "");
      String type=p["type"] | "";
      if(!uuid(p["pinId"] | "") || !uuid(p["boxId"] | "") ||
         !Protocol::hex(p["salt"],32) || !Protocol::hex(p["hash"],64) ||
         !from || to<=from || (type!="customer" && type!="delivery") ||
         !p["singleUse"].is<bool>() || (type=="delivery" && !p["singleUse"].as<bool>())) return;
    }
    if(!save("/config.json",d)) return;
    // Transfer the already-parsed document instead of allocating a second copy.
    bool old=cooling; config=std::move(d); revision=incoming; applyFlags();
    Serial.printf_P(PSTR("[CONFIG] saved; enabled=%d cooling=%d\n"),enabled,cooling);
    if(old!=cooling) {suppressed=false; journal["suppressed"]=false;}
    // Retain only consumed IDs still in config, preventing unbounded flash growth.
    JsonDocument used; for(JsonObject p:config["pin"].as<JsonArray>()) {
      const char* id=p["pinId"] | ""; if(journal["used"][id].as<bool>()) used[id]=true;
    }
    journal["used"].set(used.as<JsonObject>()); save("/journal.json",journal);
    return;
  }
  if(topic==root+"ping") {
    String id=d["pingId"] | ""; if(!uuid(id)) return;
    JsonDocument r; r["v"]=1; r["pingId"]=id; r["ts"]=timestamp(); publish("pong",r); return;
  }
  if(topic!=root+"command") return;
  String id=d["commandId"] | "", box=d["boxId"] | "", type=d["type"] | "";
  type=Protocol::command(type.c_str());
  if(!uuid(id) || !uuid(box)) return;
  for(JsonObject cached:journal["commands"].as<JsonArray>()) if(cached["commandId"]==id) {
    JsonDocument r; r.set(cached); r.remove("delivered"); publish("command-result",r); return;
  }
  const char* error=nullptr;
  time_t expires=parseTime(d["expiresAt"]);
  int64_t issued=Protocol::utc(d["issuedAt"] | "");
  if(!expires || !issued || expires<=issued) return;
  if(time(nullptr)>=expires) error="expired";
  else if(box!=BOX_ID) error="unknown_box";
  else if(type!="unlock" && type!="deactivate" && type!="activate" && type!="maintenance_on" && type!="maintenance_off" && type!="cooler_off" && type!="reset") error="unsupported";
#if !SIMULATION_MODE && !HARDWARE_ACTIVE
  else error="hardware_fault";
#endif
  JsonDocument r; r["v"]=1; r["commandId"]=id; r["boxId"]=box; r["ok"]=error==nullptr;
  r["error"]=error; r["ts"]=timestamp();
  JsonArray cache=journal["commands"].as<JsonArray>(); if(cache.size()>=32) cache.remove(0);
  // Reserve a conservative result before action. A reboot in this window must
  // not replay an unlock, nor claim success for an action that never occurred.
  JsonObject stored=cache.add<JsonObject>(); stored.set(r.as<JsonObject>());
  if(!error) {stored["ok"]=false; stored["error"]="hardware_fault";}
  stored["delivered"]=false;
  if(!save("/journal.json",journal)) {Serial.println(F("Command refused: journal unavailable")); return;}
  if(!error) {
    if(type=="unlock") {hardware.unlock(); locked=false; unlockAt=millis()+5000;}
    else if(type=="activate" && Protocol::newer(issued,enabledAt)) {enabled=true; enabledAt=issued;}
    else if(type=="deactivate" && Protocol::newer(issued,enabledAt)) {enabled=false; enabledAt=issued;}
    else if(type=="cooler_off") {suppressed=true; hardware.stopCooling(); coolerOn=false;}
    else if(type=="reset") {hardware.reset(); locked=true; suppressed=true; coolerOn=false; unlockAt=0;}
  }
  stored.set(r.as<JsonObject>()); stored["delivered"]=false;
  journal["enabled"]=enabled; journal["enabledAt"]=enabledAt;
  journal["suppressed"]=suppressed;
  if(!save("/journal.json",journal)) return;
  if(publish("command-result",r)) {stored["delivered"]=true; save("/journal.json",journal);}
}
void status() {
  JsonDocument d; d["v"]=1; d["state"]="online"; d["ts"]=timestamp(); d["fw"]=SIMULATION_MODE ? "0.4.1-sim" : "0.4.1-hardware"; d["boxCount"]=1;
  publish("status",d,true);
}
void reading() {
#if SIMULATION_MODE || HARDWARE_ACTIVE
  if(!SIMULATION_MODE && (!sensors.doorValid || !sensors.objectValid)) return;
  JsonDocument d; d["v"]=1; d["ts"]=timestamp(); d["temperatureC"]=nullptr; d["humidityPct"]=nullptr;
  if(!isnan(sensors.temperature)) d["temperatureC"]=sensors.temperature;
  if(!isnan(sensors.humidity)) d["humidityPct"]=sensors.humidity;
  d["objectPresent"]=objectPresent; d["doorOpen"]=doorOpen; d["locked"]=locked; d["coolerOn"]=coolerOn;
  publish(String("box/")+BOX_ID+"/reading",d,false,0);
#endif
}
void serialInput() {
  while(Serial.available()) {
    char c=Serial.read(); if(c=='\r') continue;
    if(c!='\n') {if(serialLine.length()<96) serialLine+=c; continue;}
    if(serialLine=="lcd reset") hardware.restartLCD();
#if SIMULATION_MODE
    else if(serialLine.startsWith("pin ")) enterPin(serialLine.substring(4));
    else if(serialLine=="door open" && !doorOpen) {doorOpen=true; event("door_opened");}
    else if(serialLine=="door close" && doorOpen) {doorOpen=false; event("door_closed");}
    else if(serialLine=="object on" && !objectPresent) {objectPresent=true; event("object_appeared");}
    else if(serialLine=="object off" && objectPresent) {objectPresent=false; suppressed=false; event("object_removed");}
#endif
    serialLine="";
  }
}
void setup() {
  Serial.begin(115200);
#if WIFI_DIAGNOSTIC_ONLY
  // Hold active-low loads OFF; no I2C, sensor polling or actuator commands.
  for(uint8_t p : {LOCK_GPIO,COOL_GPIO,RED_GPIO,GREEN_GPIO}) {
    digitalWrite(p,HIGH); pinMode(p,OUTPUT);
  }
  Serial.println(F("[WIFI-ONLY] diagnostic: sensors, keypad, MQTT and relay actions paused"));
#else
  hardware.begin();
  sensors.begin();
#endif
  setenv("TZ","UTC0",1); tzset();
  fsReady=LittleFS.begin(); // Never auto-format: it could restore consumed PINs.
  if(fsReady) {
    if(load("/config.json",config)) {revision=config["revision"] | uint64_t(0); applyFlags();}
    if(LittleFS.exists("/journal.json") && !load("/journal.json",journal)) { fsReady=false; enabled=false; Serial.println(F("Invalid journal: PIN/command actions disabled")); }
  }
  if(!journal["events"].is<JsonArray>()) journal["events"].to<JsonArray>();
  if(!journal["commands"].is<JsonArray>()) journal["commands"].to<JsonArray>();
  // Older journal files have no keypad state. Reject malformed new state.
  if(!journal["keypad"].isNull() &&
     (!journal["keypad"]["failures"].is<unsigned>() ||
      !journal["keypad"]["until"].is<int64_t>() ||
      !pinGuard.restore(journal["keypad"]["failures"].as<unsigned>(),
                        journal["keypad"]["until"].as<int64_t>()))) {
    fsReady=false; enabled=false; Serial.println(F("Invalid keypad journal: access disabled"));
  }
  root=String("locker/")+LOCATION_ID+"/";
  static BearSSL::X509List ca(MQTT_ROOT_CA); transport.setTrustAnchors(&ca);
  // ESP8266 TLS handshakes may exceed 5 s, especially over a phone hotspot.
  transport.setTimeout(15000);
  transport.setSession(&tlsSession);
  connectWiFi(); configTime(0,0,"pool.ntp.org","time.google.com");
  if(fsReady && journal["enabledAt"].as<int64_t>()>enabledAt) {
    enabledAt=journal["enabledAt"]; enabled=journal["enabled"] | false;
  }
  suppressed=journal["suppressed"] | false;
  Serial.println(F("ChillPod ready; check configured hardware mode"));
  Serial.println(F("[BOOT] RAM profile=staged TLS; firmware=0.4.1"));
#if HARDWARE_ACTIVE && !WIFI_DIAGNOSTIC_ONLY
  Serial.println(F("[HARDWARE] PIN via keypad; # submit, * backspace. Unlock=D7 5s; door=A0; object=HC-SR04 D8/D5"));
  Serial.printf_P(PSTR("[HARDWARE] cooling configured=%d\n"),COOLING_CONFIGURED);
#endif
  Serial.printf_P(PSTR("[BOOT] mode=%s storage=%s freeHeap=%u\n"),SIMULATION_MODE?"simulation":"hardware",fsReady?"OK":"FAILED",ESP.getFreeHeap());
  Serial.println(String("[BOOT] reset reason: ")+ESP.getResetReason());
  Serial.println(String("[BOOT] reset info: ")+ESP.getResetInfo());
}
void loop() {
#if WIFI_DIAGNOSTIC_ONLY
  maintainWiFi();
  static uint32_t wifiOnlyAt=0;
  if(millis()-wifiOnlyAt>=5000) {
    wifiOnlyAt=millis();
    Serial.printf_P(PSTR("[WIFI-ONLY] status=%d time=%s heap=%u\n"),int(WiFi.status()),synced()?"OK":"WAIT",ESP.getFreeHeap());
    if(WiFi.status()==WL_CONNECTED) Serial.println(String("[WIFI-ONLY] connected IP=")+WiFi.localIP().toString());
  }
  delay(5);
  return;
#endif
  static uint32_t diagnosticAt=0;
  if(millis()-diagnosticAt>=5000) {
    diagnosticAt=millis();
    Serial.printf_P(PSTR("[STATUS] wifi=%d time=%s mqtt=%s storage=%s config=%s heap=%u\n"),
      int(WiFi.status()),synced()?"OK":"WAIT",brokerConnected()?"ONLINE":"OFFLINE",
      fsReady?"OK":"FAILED",revision?"YES":"NO",ESP.getFreeHeap());
    if(WiFi.status()==WL_CONNECTED) Serial.println(String("[WIFI] IP: ")+WiFi.localIP().toString());
    else Serial.println(F("[WIFI] waiting for hotspot (2.4 GHz); check local credentials"));
    if(!MQTT_HOST[0]) Serial.println(F("[MQTT] broker host is empty"));
#if HARDWARE_ACTIVE
    Serial.printf_P(PSTR("[SENSOR] reed=%d door=%s distance=%.1fcm object=%s fresh=%d\n"),
      sensors.reedRaw,sensors.doorValid?(sensors.door?"OPEN":"CLOSED"):"UNKNOWN",
      sensors.distance,sensors.objectValid?(sensors.object?"PRESENT":"EMPTY"):"UNKNOWN",sensors.objectFresh());
    Serial.printf_P(PSTR("[COOL] configured=%d config=%d suppressed=%d cutoff=%d temperature=%.1f output=%s D0=%d\n"),
      COOLING_CONFIGURED,cooling,suppressed,hardware.coolingCutoff(),sensors.temperature,
      coolerOn?"ON":"OFF",digitalRead(COOL_GPIO));
#endif
  }
  if(synced() && pinGuard.expire(time(nullptr))) savePinGuard();
  maintainWiFi(); serialInput();
  bool radioBusy=wifiRadioBusy();
  bool allowPin=synced() && fsReady && revision>0 && enabled && !pinGuard.blocked(time(nullptr));
  String pin=radioBusy ? String() : hardware.pollPin(allowPin,pinGuard.blocked(synced() ? time(nullptr) : 0));
  if(hardware.takeRebootRequest()) {
    // All journal mutations are persisted when made. Do not allocate or rewrite
    // files here: this recovery shortcut must also work with low free heap.
    hardware.reset();
    Serial.println(F("[RESTART] keypad 123#; outputs OFF; restarting ESP"));
    Serial.flush();
    delay(50);
    ESP.restart();
    return;
  }
  if(hardware.takeLockoutReset()) {
    pinGuard.success();
    if(savePinGuard()) hardware.showPinResult("LOCKOUT CLEARED");
  }
  if(pin.length()) enterPin(pin);
  if(hardware.takeCoolingTestFinished()) {
    coolerOn=false; hardware.showPinResult("COOL TEST OFF");
  }
  if(hardware.takeCoolingTestRequest()) {
    // Keep normal booking control suppressed after the demo timer expires.
    suppressed=true; journal["suppressed"]=true;
    if(!save("/journal.json",journal)) hardware.showPinResult("STORAGE ERROR");
    else if(hardware.startCoolingTest()) hardware.showPinResult("COOL TEST 5s");
    else hardware.showPinResult("COOL TEST DENIED");
  }
  sensors.tick(!radioBusy);
  if(sensors.doorValid && doorOpen!=sensors.door) {doorOpen=sensors.door; event(doorOpen ? "door_opened" : "door_closed");}
  if(sensors.objectValid && objectPresent!=sensors.object) {objectPresent=sensors.object; if(!objectPresent) suppressed=false; event(objectPresent ? "object_appeared" : "object_removed");}
  if(unlockAt && (int32_t)(millis()-unlockAt)>=0) {locked=true; unlockAt=0;}
#if SIMULATION_MODE
  coolerOn=cooling && objectPresent && !suppressed;
#else
  locked=hardware.isLocked();
  coolerOn=hardware.cooling(cooling && objectPresent && !suppressed && fsReady && synced() && sensors.objectFresh() && sensors.doorValid && !doorOpen,sensors.temperature);
#endif
  if(!radioBusy) hardware.display(brokerConnected(),synced() && fsReady && revision>0,enabled,doorOpen,objectPresent,sensors.temperature,coolerOn,
                   pinGuard.remaining(synced() ? time(nullptr) : 0));
  // Drain callbacks already accepted before a disconnect, freeing their payloads
  // and recording command results for retry rather than letting them block TLS.
  if(!brokerConnected() && inboxCount) processMessage();
  if(WiFi.status()==WL_CONNECTED && synced() && MQTT_HOST[0] && (int32_t)(millis()-retryAt)>=0 && !brokerConnected()) {
    mqtt.reset(); // Free MQTT buffers before attempting any TLS allocation.
    transport.stop();
    transport.setTimeout(15000);
    bool parkedJournal=fsReady && !journal.overflowed() && LittleFS.exists("/journal.json");
    bool parkedConfig=fsReady && revision>0 && LittleFS.exists("/config.json");
    if(parkedJournal) journal.clear();
    if(parkedConfig) config.clear();
    // Only reduce TLS records after the broker explicitly advertises MFLN.
    // A failed/unsupported probe retains the interoperable 16 KiB receive size.
    if(!fragmentProbed && MemoryBudget::handshake(ESP.getFreeHeap(),ESP.getMaxFreeBlockSize())) {
      fragmentProbed=true;
      smallTlsRecords=BearSSL::WiFiClientSecure::probeMaxFragmentLength(MQTT_HOST,MQTT_PORT,4096);
      Serial.printf_P(PSTR("[TLS] MFLN 4096=%s\n"),smallTlsRecords ? "supported" : "unavailable; using 16384");
    }
    transport.setBufferSizes(smallTlsRecords ? 4096 : 16384,512);
    const uint32_t heap=ESP.getFreeHeap(), block=ESP.getMaxFreeBlockSize();
    Serial.printf_P(PSTR("[TLS] before handshake heap=%u largestBlock=%u\n"),heap,block);
    // Standard TLS receive buffer is kept at 16 KiB for broker compatibility.
    // Avoid entering BearSSL's throwing allocations with inadequate headroom.
    bool tlsOK=false;
    if(!MemoryBudget::handshake(heap,block)) {
      Serial.println(F("[TLS] deferred: insufficient RAM; preserving local operation"));
    } else {
      Serial.println(F("[TLS] connecting with certificate validation..."));
      tlsOK=transport.connect(MQTT_HOST,MQTT_PORT)==1;
      if(!tlsOK) {
        char detail[128]={}; int error=transport.getLastSSLError(detail,sizeof(detail));
        Serial.printf_P(PSTR("[TLS] failed=%d %s\n"),error,detail);
      }
    }
    if(tlsOK) Serial.printf_P(PSTR("[TLS] connected; heap=%u largestBlock=%u\n"),ESP.getFreeHeap(),ESP.getMaxFreeBlockSize());
    if(tlsOK && MemoryBudget::mqtt(ESP.getFreeHeap(),ESP.getMaxFreeBlockSize())) {
      mqtt.reset(new(std::nothrow) MQTTClient(4096,896));
      if(mqtt) {
        mqtt->begin(MQTT_HOST,MQTT_PORT,transport);
        mqtt->onMessageAdvanced(receive);
        mqtt->setOptions(30,false,5000);
        mqtt->setWill((root+"status").c_str(),"{\"v\":1,\"state\":\"offline\"}",true,1);
        String client=String("dev-")+LOCATION_ID;
        // Reuse the verified TLS socket; do not start a second handshake.
        if(mqtt->connect(client.c_str(),MQTT_USERNAME,MQTT_PASSWORD,true))
          Serial.println(F("[MQTT] login OK"));
        else Serial.printf_P(PSTR("[MQTT] login failed error=%d connack=%d\n"),int(mqtt->lastError()),int(mqtt->returnCode()));
      }
    } else if(tlsOK) Serial.println(F("[MQTT] deferred: insufficient RAM for MQTT buffers"));
    if(!brokerConnected()) {mqtt.reset(); transport.stop();}
    bool restored=true;
    if(parkedConfig && !load("/config.json",config)) restored=false;
    if(parkedJournal && !load("/journal.json",journal)) restored=false;
    if(!restored) {
      fsReady=false; enabled=false; hardware.reset();
      mqtt.reset(); transport.stop();
      Serial.println(F("[STORAGE] restore failed; outputs off and access disabled"));
    }
    if(brokerConnected()) {
      bool ok=mqtt->subscribe(root+"command",1) && mqtt->subscribe(root+"config",1) && mqtt->subscribe(root+"ping",1);
      if(ok) {Serial.println(F("[MQTT] subscriptions OK")); retryDelay=1000; status(); statusAt=millis();}
      else {Serial.printf_P(PSTR("[MQTT] subscription failed error=%d\n"),int(mqtt->lastError())); mqtt.reset(); transport.stop();}
    }
    retryAt=millis()+retryDelay; retryDelay=min(retryDelay*2,uint32_t(30000));
  }
  if(brokerConnected()) {
    mqtt->loop(); processMessage(); flushEvents();
    for(JsonObject cached:journal["commands"].as<JsonArray>()) if(!cached["delivered"].as<bool>()) {
      JsonDocument r; r.set(cached); r.remove("delivered");
      if(publish("command-result",r)) {cached["delivered"]=true; save("/journal.json",journal);}
      break;
    }
    if(inboxOverflow) {inboxOverflow=false; mqtt->disconnect(); Serial.println(F("Inbox overflow: reconnect required; verify commands via BE timeout"));}
    if(millis()-statusAt>=5000) {statusAt=millis(); status();}
    if(millis()-readingAt>=5000) {readingAt=millis(); reading();}
  }
  delay(1);
}
