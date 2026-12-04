#include "PinGuard.h"
#include <cassert>
int main() {
  PinGuard guard;
  assert(!guard.blocked(1000));
  for(int i=1;i<5;++i) {
    guard.reject(1000+i);
    assert(guard.failures==i && !guard.blocked(1000+i));
  }
  guard.reject(1005);
  assert(guard.failures==5 && guard.until==1185);
  assert(guard.blocked(1005) && guard.remaining(1005)==180);
  assert(guard.remaining(1184)==1);
  guard.reject(1100); // Attempts while locked neither reset nor extend deadline.
  assert(guard.until==1185);
  PinGuard reboot;
  assert(reboot.restore(guard.failures,guard.until));
  assert(reboot.blocked(0)); // Clock unknown after reboot: do not bypass lockout.
  assert(reboot.blocked(1184));
  assert(!reboot.blocked(1185));
  assert(reboot.expire(1185));
  assert(reboot.failures==0 && reboot.until==0);
  assert(!reboot.expire(1186));
  reboot.reject(1200); reboot.reject(1201); reboot.success();
  assert(reboot.failures==0 && !reboot.blocked(1202));
  assert(!reboot.restore(6,0)); assert(!reboot.restore(5,0));
  assert(!reboot.restore(0,2000)); assert(!reboot.restore(2,-1));
  assert(reboot.restore(4,0)); reboot.reject(1300);
  assert(reboot.blocked(1300));
  assert(reboot.remaining(1)==180); // Backward time cannot overflow countdown.
  PinGuard noClock; noClock.reject(0); assert(noClock.failures==0);
}
