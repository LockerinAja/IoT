#pragma once
#include <stdint.h>

// UTC seconds are used so the deadline survives reboot. No Arduino dependency.
class PinGuard {
public:
  static constexpr uint8_t LIMIT=5;
  static constexpr uint32_t LOCK_SECONDS=180;
  uint8_t failures=0;
  int64_t until=0;

  bool restore(unsigned count, int64_t deadline) {
    if(count>LIMIT || deadline<0 || (count==LIMIT)!=(deadline>0)) return false;
    failures=static_cast<uint8_t>(count); until=deadline; return true;
  }
  bool blocked(int64_t now) const {return until>0 && (now<=0 || now<until);}
  uint32_t remaining(int64_t now) const {
    if(!blocked(now)) return 0;
    if(now<=0 || until-now>LOCK_SECONDS) return LOCK_SECONDS;
    return static_cast<uint32_t>(until-now);
  }
  bool expire(int64_t now) {
    if(until>0 && now>=until) {success(); return true;}
    return false;
  }
  void success() {failures=0; until=0;}
  void reject(int64_t now) {
    if(now<=0 || blocked(now)) return;
    expire(now);
    if(++failures>=LIMIT) {failures=LIMIT; until=now+LOCK_SECONDS;}
  }
};
