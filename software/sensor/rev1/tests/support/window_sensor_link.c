#include "stm8l15x.h"
#include "platform/sensor.h"
#include "app/identity.h"
#include "app/packet.h"
#include "app/inputs.h"
#include "app/sensor.h"
#include "app/radio.h"
#include "sensor_events.h"

static uint32_t sensor_probe_identity;

#if STM8_UART_ENABLED
#include "app/validation_service.h"
#include "platform/uart.h"
static Validation validation;
#endif

static PlatformInputs sensor_probe_inputs;
static Sensor sensor_probe_lifecycle;
static Radio sensor_probe_radio;

int main(void)
{
    (void)platform_sensor_init();
    platform_inputs_snapshot(&sensor_probe_inputs);
    stm8_events_pause();
    stm8_events_resume();
    (void)identity_boot(&sensor_probe_identity);
    sensor_init(&sensor_probe_lifecycle, sensor_probe_identity, sensor_probe_inputs.tick);
    (void)sensor_poll(&sensor_probe_lifecycle, &sensor_probe_inputs, true);
    (void)sensor_timed(&sensor_probe_lifecycle);
    radio_init(&sensor_probe_radio, sensor_probe_inputs.tick);
    (void)radio_poll(&sensor_probe_radio, &sensor_probe_inputs);
    (void)radio_start(&sensor_probe_radio, sensor_probe_lifecycle.packet, sensor_probe_inputs.tick);
    (void)ITC_GetCPUCC();
#if STM8_UART_ENABLED
    validation_init(&validation);
    if (platform_uart_init()) {
        (void)validation_service_poll(&validation);
    }
#endif
    for (;;) {
        nop();
    }
}