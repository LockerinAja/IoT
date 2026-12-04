#define ARDUINOJSON_POOL_CAPACITY 32
#include <ArduinoJson.h>
#include <cassert>
#include <cstdlib>
#include <cstring>
class TestAllocator : public ArduinoJson::Allocator {
public:
 bool exhausted=false;
 void* allocate(size_t n) override {return exhausted?nullptr:std::malloc(n);}
 void* reallocate(void* p,size_t n) override {return exhausted?nullptr:std::realloc(p,n);}
 void deallocate(void* p) override {std::free(p);}
};
int main() {
 TestAllocator allocator;
 JsonDocument journal(&allocator);
 auto q=journal["events"].to<JsonArray>();
 auto e=q.add<JsonObject>(); e["v"]=1;
 e["eventId"]="11111111-1111-4111-8111-111111111111";
 e["ts"]="2026-12-03T10:00:00Z"; e["type"]="door_opened"; e["queued"]=false;
 assert(!journal.overflowed());
 allocator.exhausted=true;
 JsonDocument clone(&allocator); clone.set(q[0]);
 assert(clone.overflowed()); // Reproduce the old allocation failure.
 char payload[768]; auto value=q[0].as<JsonVariantConst>();
 size_t size=measureJson(value);
 assert(size<sizeof(payload));
 assert(serializeJson(value,payload,sizeof(payload))==size);
 assert(std::strstr(payload,"door_opened"));
 assert(q.size()==1); // Encoding never consumes the event before MQTT success.
 allocator.exhausted=false;
 JsonDocument parsed;
 assert(!deserializeJson(parsed,payload));
 assert(parsed["v"]==1 && parsed["type"]=="door_opened");
 journal["used"]["delivery-pin-id"]=true;
 journal["keypad"]["failures"]=5;
 journal["keypad"]["until"]=1796290000LL;
 auto command=journal["commands"].to<JsonArray>().add<JsonObject>();
 command["commandId"]="command-id"; command["ok"]=true;
 std::string persisted;
 serializeJson(journal,persisted);
 journal.clear(); // Simulate parking only RAM during the handshake.
 assert(!deserializeJson(journal,persisted));
 assert(journal["events"].size()==1);
 assert(journal["used"]["delivery-pin-id"]==true);
 assert(journal["keypad"]["failures"]==5);
 assert(journal["keypad"]["until"]==1796290000LL);
 assert(journal["commands"][0]["commandId"]=="command-id");
}
