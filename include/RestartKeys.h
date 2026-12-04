#pragma once
#include <stdint.h>
// Fixed storage: available even while normal PIN entry is disabled.
class RestartKeys {
  char text[10]={};
  uint8_t count=0;
  uint32_t last=0;
public:
  bool press(char key, uint32_t now) {
    if(count && uint32_t(now-last)>30000) count=0;
    last=now;
    if(key=='#') {
      bool match=count==3 && text[0]=='1' && text[1]=='2' && text[2]=='3';
      count=0; return match;
    }
    if(key=='*') {if(count) --count;}
    else if(count<sizeof(text)) text[count++]=key;
    return false;
  }
  void clear() {count=0;}
};
