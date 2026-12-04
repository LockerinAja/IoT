#include "CoolingPolicy.h"
#include <cassert>
int main() {
 CoolingPolicy exact;
 assert(!exact.update(0,true,21.9f,20,2,5,960000));
 assert(exact.update(1,true,22,20,2,5,960000));
 assert(exact.update(2,true,21,20,2,5,960000));
 assert(!exact.update(3,true,20,20,2,5,960000));
 assert(!exact.update(4,true,21,20,2,5,960000));
 assert(exact.update(5,true,22,20,2,5,960000));
 assert(!exact.update(6,false,23,20,2,5,960000));
 CoolingPolicy p;
 assert(!p.update(0,true,30,NAN,2,5,10000));
 assert(!p.update(0,false,30,20,2,5,10000));
 assert(p.update(100,true,23,20,2,5,10000));
 assert(p.update(200,true,21,20,2,5,10000));
 assert(!p.update(300,true,20,20,2,5,10000));
 assert(!p.update(400,true,21,20,2,5,10000));
 assert(p.update(500,true,23,20,2,5,10000));
 assert(!p.update(600,true,NAN,20,2,5,10000));
 assert(p.update(700,true,23,20,2,5,10000));
 assert(!p.update(10700,true,23,20,2,5,10000)); assert(p.cutoff);
 assert(!p.update(11000,true,30,20,2,5,10000));
 CoolingPolicy q; assert(!q.update(0,true,4,20,2,5,10000)); assert(q.cutoff);
 CoolingPolicy wrap; assert(wrap.update(0xfffffff0U,true,30,20,2,5,100));
 assert(!wrap.update(100,true,30,20,2,5,100)); assert(wrap.cutoff);
}
