#include "Protocol.h"
#include <cassert>
int main() {
 using namespace Protocol;
 const char* uppercase[]={"UNLOCK","DEACTIVATE","ACTIVATE","MAINTENANCE_ON","MAINTENANCE_OFF","COOLER_OFF","RESET"};
 const char* legacy[]={"unlock","deactivate","activate","maintenance_on","maintenance_off","cooler_off","reset"};
 for(int i=0;i<7;++i) {
   assert(strcmp(command(uppercase[i]),legacy[i])==0);
   assert(strcmp(command(legacy[i]),legacy[i])==0);
 }
 assert(!*command(nullptr)); assert(!*command(""));
 assert(!*command("REBOOT")); assert(!*command("unlock "));
 assert(!*command("Unlock"));
 assert(utc("2026-11-03T00:00:00Z")==1793664000LL);
 assert(utc("2026-11-03T00:00:00.123456789Z")==utc("2026-11-03T00:00:00Z"));
 assert(utc("2024-02-29T12:00:00Z")>0);
 assert(!utc("2025-02-29T12:00:00Z"));
 assert(!utc("2026-11-03T24:00:00Z"));
 assert(!utc("2026-11-03T00:00:00.badZ"));
 assert(!utc("2026-11-03T00:00:00.Z"));
 assert(!utc("2026-11-03T00:00:00+07:00"));
 assert(!utc(nullptr)); assert(!hex("nothex",6));
 assert(hex("00112233445566778899aabbccddeeff",32));
 assert(!newer(99,100)); assert(newer(100,100)); assert(!newer(0,0));
}
