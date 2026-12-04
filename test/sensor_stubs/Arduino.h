#pragma once
#include <stdint.h>
#include <math.h>
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define A0 17
extern uint32_t testNow;
extern unsigned testAdcCalls;
extern int testReed;
inline uint32_t millis(){return testNow;}
inline int analogRead(int){++testAdcCalls; return testReed;}
inline int digitalRead(int){return HIGH;}
inline void pinMode(int,int){}
inline void digitalWrite(int,int){}
inline void delayMicroseconds(int){}
inline unsigned long pulseIn(int,int,int){return 0;}
