#include "app/controller.h"
#include "platform/output.h"

bool controller_init(Controller *controller, uint8_t limit)
{
    if (!counter_init(&controller->counter, limit)) {
        return false;
    }
    platform_output_publish(controller->counter.value);
    return true;
}

void controller_step(Controller *controller)
{
    platform_output_publish(counter_advance(&controller->counter));
}

void controller_reset(Controller *controller)
{
    counter_reset(&controller->counter);
    platform_output_publish(controller->counter.value);
}