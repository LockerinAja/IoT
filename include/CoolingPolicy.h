#pragma once
#include <stdint.h>
#include <math.h>
struct CoolingPolicy {
  bool on=false, cutoff=false;
  uint32_t started=0;
  bool update(uint32_t now, bool allowed, float temperature, float target,
              float hysteresis, float minimum, uint32_t maximumMs) {
    if(!allowed) {on=false; return false;}
    if(cutoff || !isfinite(temperature) || !isfinite(target) ||
       !isfinite(minimum) || !isfinite(hysteresis) || hysteresis<=0 ||
       target<=minimum || !maximumMs) {on=false; return false;}
    if(temperature<=minimum || (on && now-started>=maximumMs)) {
      cutoff=true; on=false; return false;
    }
    if(!on && temperature>=target+hysteresis) {on=true; started=now;}
    else if(on && temperature<=target) on=false;
    return on;
  }
};
