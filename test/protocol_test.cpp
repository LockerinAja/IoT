#include "Protocol.h"
#include <cassert>
int main() {
 using namespace Protocol;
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
