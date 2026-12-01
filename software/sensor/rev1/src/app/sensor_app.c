#include "app/sensor_app.h"

void sensor_app_init(SensorApp *app, uint32_t identity, uint32_t now)
{
    sensor_init(&app->sensor, identity, now);
    radio_init(&app->radio, now);
}

bool sensor_app_step(SensorApp *app, bool may_sleep)
{
    PlatformInputs inputs;
    PlatformResult result;
    bool started = false;
    platform_inputs_snapshot(&inputs);
    result = radio_poll(&app->radio, &inputs);
    if (sensor_poll(&app->sensor, &inputs, result != PLATFORM_PENDING) == SENSOR_SEND_PACKET) {
        started = radio_start(&app->radio, app->sensor.packet, inputs.tick);
    }
#if STM8_UART_ENABLED
    /* The validation image polls UART RX continuously and never sleeps. */
    (void)may_sleep;
#else
    {
        RadioActivity activity = radio_activity(&app->radio);
        /* An in-flight SPI transfer or ready wait must be polled, never slept on. */
        if (may_sleep && activity != RADIO_POLL) {
            (void)platform_sensor_sleep(&inputs, activity != RADIO_IDLE || sensor_timed(&app->sensor));
        }
    }
#endif
    return started;
}
