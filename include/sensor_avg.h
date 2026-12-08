#ifndef __SENSOR_AVG_H__
#define __SENSOR_AVG_H__

#include <Arduino.h>
#include "global.h"

extern SemaphoreHandle_t xSensorMutex;

void addSample();
bool getAverage(float *glob_temperature_avg, float *glob_humidity_avg);
const char *humLevel(float glob_humidity);

#endif