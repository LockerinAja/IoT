#pragma once
#include "HardwareConfig.h"
#ifndef DHT_GPIO
#define DHT_GPIO (HARDWARE_ACTIVE ? 12 : -1)
#endif
#ifndef DOOR_GPIO
#define DOOR_GPIO -1
#endif
#ifndef DOOR_ANALOG
#define DOOR_ANALOG HARDWARE_ACTIVE
#endif
#ifndef DOOR_OPEN_LEVEL
#define DOOR_OPEN_LEVEL HIGH
#endif
#ifndef SONAR_TRIG_GPIO
#define SONAR_TRIG_GPIO (HARDWARE_ACTIVE ? 15 : -1)
#endif
#ifndef SONAR_ECHO_GPIO
#define SONAR_ECHO_GPIO (HARDWARE_ACTIVE ? 14 : -1)
#endif
#ifndef OBJECT_ENTER_CM
#define OBJECT_ENTER_CM 15.0f
#endif
#ifndef OBJECT_EXIT_CM
#define OBJECT_EXIT_CM 18.0f
#endif
