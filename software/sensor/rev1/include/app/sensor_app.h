#ifndef APP_SENSOR_APP_H
#define APP_SENSOR_APP_H

#include "app/radio.h"
#include "app/sensor.h"

typedef struct {
    Sensor sensor;
    Radio radio;
} SensorApp;

void sensor_app_init(SensorApp *app, uint32_t identity, uint32_t now);
bool sensor_app_step(SensorApp *app, bool may_sleep);

#endif
