#pragma once
// GPIO numbers, NOT NodeMCU D-label numbers. -1 disables a sensor.
// Override these in DeviceConfig.h after confirming wiring.
#ifndef DHT_GPIO
#define DHT_GPIO -1
#endif
#ifndef DOOR_GPIO
#define DOOR_GPIO -1
#endif
#ifndef DOOR_OPEN_LEVEL
#define DOOR_OPEN_LEVEL HIGH
#endif
#ifndef SONAR_TRIG_GPIO
#define SONAR_TRIG_GPIO -1
#endif
#ifndef SONAR_ECHO_GPIO
#define SONAR_ECHO_GPIO -1
#endif
#ifndef OBJECT_ENTER_CM
#define OBJECT_ENTER_CM 10.0f
#endif
#ifndef OBJECT_EXIT_CM
#define OBJECT_EXIT_CM 13.0f
#endif
