#define DHT_GPIO -1
#define DOOR_ANALOG 1
#define SONAR_TRIG_GPIO -1
#define SONAR_ECHO_GPIO -1
#include "Sensors.h"
#include <cassert>
uint32_t testNow=0;
unsigned testAdcCalls=0;
int testReed=5;
int main(){
 Sensors sensor;
 for(testNow=0;testNow<=200;++testNow) sensor.tick();
 assert(testAdcCalls==2);
 assert(sensor.doorValid && !sensor.door);
 testReed=1000;
 for(;testNow<=400;++testNow) sensor.tick();
 assert(testAdcCalls==4 && sensor.door);
 for(;testNow<=1000;++testNow) sensor.tick(false);
 assert(testAdcCalls==4); // ADC completely paused during radio scan/join.
 sensor.tick();
 assert(testAdcCalls==5); // Resume normally; do not catch up in a tight burst.
 for(unsigned i=0;i<50;++i) sensor.tick();
 assert(testAdcCalls==5);
}
