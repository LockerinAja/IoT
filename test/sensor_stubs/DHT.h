#pragma once
#include <math.h>
#define DHT22 22
class DHT {
public:
 DHT(int,int){}
 void begin(){}
 float readTemperature(){return NAN;}
 float readHumidity(){return NAN;}
};
