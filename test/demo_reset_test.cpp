#include "DemoReset.h"
#include "PinGuard.h"
#include <cassert>
int main() {
  DemoReset star('*');
  assert(!star.press('*',1,true));
  assert(!star.press('#',2,true));
  assert(!star.press('*',3,true));
  assert(!star.press('*',4,true));
  assert(star.press('*',5,true));
  DemoReset reset;
  assert(!reset.press('#',100,true));
  assert(!reset.press('#',200,true));
  assert(reset.press('#',300,true));
  assert(!reset.press('#',400,false));
  assert(!reset.press('#',500,false));
  assert(!reset.press('#',600,false));
  assert(!reset.press('#',700,true));
  assert(!reset.press('A',800,true));
  assert(!reset.press('#',900,true));
  assert(!reset.press('#',3000,true)); // Timeout starts a new sequence.
  assert(!reset.press('#',3100,true));
  assert(reset.press('#',3200,true));
  PinGuard guard; assert(guard.restore(5,5000));
  guard.success(); assert(guard.until==0 && guard.failures==0);
  DemoReset wrap;
  assert(!wrap.press('#',0xfffffff0U,true));
  assert(!wrap.press('#',100,true));
  assert(wrap.press('#',200,true));
}
