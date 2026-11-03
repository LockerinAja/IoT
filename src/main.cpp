#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <WiFiClientSecureBearSSL.h>
#include <LittleFS.h>
#include <MQTT.h>
#include <ArduinoJson.h>
#include <time.h>
#include <bearssl/bearssl.h>
#include "wifiConnection/WifiManager.h"
#if __has_include("DeviceConfig.h")
#include "DeviceConfig.h"
#else
#include "DeviceConfig.example.h"
#endif

#include "Sensors.h"
#include "Protocol.h"
static Sensors sensors;
// One board owns one box. No GPIO is touched by this transport/simulation adapter.
static BearSSL::WiFiClientSecure transport;
static MQTTClient mqtt(8192, 1024);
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
  File f=LittleFS.open(temp,"w"); if(!f) return false;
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
bool publish(const String& suffix, JsonDocument& doc, bool retained=false, int qos=1) {
  if(!mqtt.connected() || !synced()) return false;
  String payload; serializeJson(doc,payload);
  return mqtt.publish(root+suffix,payload,retained,qos);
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
  if(q.size() && mqtt.connected()) {
    JsonDocument d; d.set(q[0]);
    if(publish(String("box/")+BOX_ID+"/event",d)) {q.remove(0); save("/journal.json",journal);}
  }
}
bool event(const char* type, const char* pinId=nullptr, const char* pinType=nullptr) {
  if(!synced() || !fsReady) return false;
  JsonArray q=journal["events"].as<JsonArray>();
  if(q.size()>=100) q.remove(0);
  JsonObject e=q.add<JsonObject>(); e["v"]=1; e["eventId"]=newId();
  e["ts"]=timestamp(); e["type"]=type; e["queued"]=!mqtt.connected();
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
void enterPin(const String& value) {
  if(!synced() || !enabled || value.length()!=10 || !fsReady) return;
  for(char c:value) if(!((c>='0'&&c<='9')||(c>='A'&&c<='D'))) return;
  for(JsonObject p:config["pin"].as<JsonArray>()) {
    const char* id=p["pinId"] | "";
    if(p["boxId"] != BOX_ID || journal["used"][id].as<bool>()) continue;
    time_t now=time(nullptr);
    if(now<parseTime(p["validFrom"]) || now>=parseTime(p["validTo"])) continue;
    String expected=p["hash"] | "";
    if(expected.length()!=64 || hashPin(p["salt"],value)!=expected) continue;
    if(p["singleUse"] | false) journal["used"][id]=true;
    // Persist consumed flag and event together before releasing simulated lock.
    if(!event("pin_used",id,p["type"] | "customer")) return;
    locked=false; unlockAt=millis()+5000; Serial.println("PIN accepted (simulation)"); return;
  }
  Serial.println("PIN rejected");
}

// Inbound work is deferred to loop: never publish recursively from callback.
struct Inbound { String topic, payload; };
static Inbound inbox[8];
static uint8_t inboxHead=0, inboxCount=0;
void receive(String& topic,String& payload) {
  if(inboxCount<8) { uint8_t slot=(inboxHead+inboxCount)%8; inbox[slot].topic=topic; inbox[slot].payload=payload; ++inboxCount; }
  else inboxOverflow=true; // Disconnect from loop, never inside callback.
}
void processMessage() {
  if(!inboxCount) return;
  JsonDocument d; auto err=deserializeJson(d,inbox[inboxHead].payload);
  String topic=inbox[inboxHead].topic; inbox[inboxHead].payload=""; inbox[inboxHead].topic=""; inboxHead=(inboxHead+1)%8; --inboxCount;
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
    bool old=cooling; config.set(d); revision=incoming; applyFlags();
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
#if !SIMULATION_MODE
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
  if(!save("/journal.json",journal)) {Serial.println("Command refused: journal unavailable"); return;}
  if(!error) {
    if(type=="unlock") {locked=false; unlockAt=millis()+5000;}
    else if(type=="activate" && Protocol::newer(issued,enabledAt)) {enabled=true; enabledAt=issued;}
    else if(type=="deactivate" && Protocol::newer(issued,enabledAt)) {enabled=false; enabledAt=issued;}
    else if(type=="cooler_off") suppressed=true;
    else if(type=="reset") {locked=true; objectPresent=false; doorOpen=false; suppressed=false; unlockAt=0;}
  }
  stored.set(r.as<JsonObject>()); stored["delivered"]=false;
  journal["enabled"]=enabled; journal["enabledAt"]=enabledAt;
  journal["suppressed"]=suppressed;
  if(!save("/journal.json",journal)) return;
  if(publish("command-result",r)) {stored["delivered"]=true; save("/journal.json",journal);}
}
void status() {
  JsonDocument d; d["v"]=1; d["state"]="online"; d["ts"]=timestamp(); d["fw"]=SIMULATION_MODE ? "0.2.0-sim" : "0.2.0-sensors"; d["boxCount"]=1;
  publish("status",d,true);
}
void reading() {
#if SIMULATION_MODE
  JsonDocument d; d["v"]=1; d["ts"]=timestamp(); d["temperatureC"]=nullptr; d["humidityPct"]=nullptr;
  if(!isnan(sensors.temperature)) d["temperatureC"]=sensors.temperature;
  if(!isnan(sensors.humidity)) d["humidityPct"]=sensors.humidity;
  d["objectPresent"]=objectPresent; d["doorOpen"]=doorOpen; d["locked"]=locked; d["coolerOn"]=coolerOn;
  publish(String("box/")+BOX_ID+"/reading",d,false,0);
#endif
}
void serialInput() {
#if SIMULATION_MODE
  while(Serial.available()) {
    char c=Serial.read(); if(c=='\r') continue;
    if(c!='\n') {if(serialLine.length()<96) serialLine+=c; continue;}
    if(serialLine.startsWith("pin ")) enterPin(serialLine.substring(4));
    else if(serialLine=="door open" && !doorOpen) {doorOpen=true; event("door_opened");}
    else if(serialLine=="door close" && doorOpen) {doorOpen=false; event("door_closed");}
    else if(serialLine=="object on" && !objectPresent) {objectPresent=true; event("object_appeared");}
    else if(serialLine=="object off" && objectPresent) {objectPresent=false; suppressed=false; event("object_removed");}
    serialLine="";
  }
#endif
}
void setup() {
  sensors.begin();
  Serial.begin(115200); setenv("TZ","UTC0",1); tzset();
  fsReady=LittleFS.begin(); // Never auto-format: it could restore consumed PINs.
  if(fsReady) {
    if(load("/config.json",config)) {revision=config["revision"] | uint64_t(0); applyFlags();}
    if(LittleFS.exists("/journal.json") && !load("/journal.json",journal)) { fsReady=false; enabled=false; Serial.println("Invalid journal: PIN/command actions disabled"); }
  }
  if(!journal["events"].is<JsonArray>()) journal["events"].to<JsonArray>();
  if(!journal["commands"].is<JsonArray>()) journal["commands"].to<JsonArray>();
  root=String("locker/")+LOCATION_ID+"/";
  static BearSSL::X509List ca(MQTT_ROOT_CA); transport.setTrustAnchors(&ca);
  transport.setTimeout(5000);
  mqtt.begin(MQTT_HOST,MQTT_PORT,transport); mqtt.onMessage(receive);
  mqtt.setOptions(30,false,5000);
  mqtt.setWill((root+"status").c_str(),"{\"v\":1,\"state\":\"offline\"}",true,1);
  connectWiFi(); configTime(0,0,"pool.ntp.org","time.google.com");
  if(fsReady && journal["enabledAt"].as<int64_t>()>enabledAt) {
    enabledAt=journal["enabledAt"]; enabled=journal["enabled"] | false;
  }
  suppressed=journal["suppressed"] | false;
  Serial.println("ChillPod ready; no actuator GPIO output");
}
void loop() {
  maintainWiFi(); serialInput();
  sensors.tick();
  if(sensors.doorValid && doorOpen!=sensors.door) {doorOpen=sensors.door; event(doorOpen ? "door_opened" : "door_closed");}
  if(sensors.objectValid && objectPresent!=sensors.object) {objectPresent=sensors.object; if(!objectPresent) suppressed=false; event(objectPresent ? "object_appeared" : "object_removed");}
  if(unlockAt && (int32_t)(millis()-unlockAt)>=0) {locked=true; unlockAt=0;}
#if SIMULATION_MODE
  coolerOn=cooling && objectPresent && !suppressed;
#else
  coolerOn=false; // Actuator adapter not provisioned.
#endif
  if(WiFi.status()==WL_CONNECTED && synced() && MQTT_HOST[0] && (int32_t)(millis()-retryAt)>=0 && !mqtt.connected()) {
    String client=String("dev-")+LOCATION_ID;
    if(mqtt.connect(client.c_str(),MQTT_USERNAME,MQTT_PASSWORD)) {
      bool ok=mqtt.subscribe(root+"command",1) && mqtt.subscribe(root+"config",1) && mqtt.subscribe(root+"ping",1);
      if(ok) {retryDelay=1000; status(); statusAt=millis();}
      else mqtt.disconnect();
    }
    retryAt=millis()+retryDelay; retryDelay=min(retryDelay*2,uint32_t(30000));
  }
  if(mqtt.connected()) {
    mqtt.loop(); processMessage(); flushEvents();
    for(JsonObject cached:journal["commands"].as<JsonArray>()) if(!cached["delivered"].as<bool>()) {
      JsonDocument r; r.set(cached); r.remove("delivered");
      if(publish("command-result",r)) {cached["delivered"]=true; save("/journal.json",journal);}
      break;
    }
    if(inboxOverflow) {inboxOverflow=false; mqtt.disconnect(); Serial.println("Inbox overflow: reconnect required; verify commands via BE timeout");}
    if(millis()-statusAt>=5000) {statusAt=millis(); status();}
    if(millis()-readingAt>=5000) {readingAt=millis(); reading();}
  }
  delay(1);
}
