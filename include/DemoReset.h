#pragma once
#include <stdint.h>
// Call only for distinct presses after release, never each poll while held.
class DemoReset {
  char trigger;
  uint8_t count=0;
  uint32_t last=0;
public:
  explicit DemoReset(char key='#') : trigger(key) {}
  bool press(char key, uint32_t now, bool locked) {
    if(!locked || key!=trigger) {count=0; return false;}
    if(count && now-last>2000) count=0;
    last=now;
    if(++count==3) {count=0; return true;}
    return false;
  }
};
