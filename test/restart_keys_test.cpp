#include "RestartKeys.h"
#include <cassert>
int main() {
  RestartKeys keys;
  assert(!keys.press('1',0)); assert(!keys.press('2',1));
  assert(!keys.press('3',2)); assert(keys.press('#',3));
  for(char k : "9123") if(k) assert(!keys.press(k,10));
  assert(!keys.press('#',11));
  keys.press('1',20); keys.press('2',21); keys.press('4',22);
  keys.press('*',23); keys.press('3',24); assert(keys.press('#',25));
  keys.press('1',100); keys.press('2',101); keys.press('3',30102);
  assert(!keys.press('#',30103));
  keys.press('1',40000); keys.clear(); keys.press('2',40001);
  keys.press('3',40002); assert(!keys.press('#',40003));
}
