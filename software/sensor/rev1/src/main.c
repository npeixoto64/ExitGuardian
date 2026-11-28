#include "app/controller.h"
#include "app/validation_service.h"
#include "platform/uart.h"

static Controller controller;
static Validation validation;

int main(void)
{
    validation_init(&validation);
    if (!controller_init(&controller, 10) || !platform_uart_init() ||
        !platform_uart_write("LOG:START\n")) {
        for (;;) {
        }
    }
    for (;;) {
        controller_step(&controller);
        if (!validation_service_poll(&validation)) {
            for (;;) {
            }
        }
    }
}