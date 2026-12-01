#include "app/identity.h"
#include "app/sensor_app.h"
#include "platform/sensor.h"
#include "sensor_events.h"
#include "stm8l15x.h"

#if STM8_UART_ENABLED
#include "app/controller.h"
#include "app/validation_log.h"
#include "app/validation_service.h"
#include "platform/uart.h"

static Controller controller;
static Validation validation;
#endif

static SensorApp app;

int main(void)
{
    PlatformInputs inputs;
    uint32_t identity;
    if (!platform_sensor_init()) {
        for (;;) {
        }
    }
    platform_inputs_snapshot(&inputs);
    if (!identity_boot(&identity)) {
        for (;;) {
        }
    }
    sensor_app_init(&app, identity, inputs.tick);
    enableInterrupts();
#if STM8_UART_ENABLED
    validation_init(&validation);
    if (!controller_init(&controller, 10) || !platform_uart_init() ||
        !platform_uart_write("LOG:START\n")) {
        for (;;) {
        }
    }
    for (;;) {
        if (sensor_app_step(&app, false) &&
            !validation_log_emit(app.sensor.packet, app.sensor.cause)) {
            for (;;) {
            }
        }
        controller_step(&controller);
        if (!validation_service_poll(&validation)) {
            for (;;) {
            }
        }
    }
#else
    for (;;) {
        (void)sensor_app_step(&app, true);
    }
#endif
}