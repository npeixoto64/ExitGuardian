#ifndef APP_CONTROLLER_H
#define APP_CONTROLLER_H

#include "app/counter.h"

typedef struct {
    Counter counter;
} Controller;

bool controller_init(Controller *controller, uint8_t limit);
void controller_step(Controller *controller);
void controller_reset(Controller *controller);

#endif