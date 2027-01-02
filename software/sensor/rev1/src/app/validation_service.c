#include "app/validation_service.h"
#include "platform/uart.h"
#include <stddef.h>

bool validation_service_poll(Validation *state)
{
    uint8_t byte;
    UartReceive received = platform_uart_receive(&byte);
    if (received == UART_ERROR) {
        validation_invalidate(state);
    } else if (received == UART_BYTE) {
        const char *response = validation_feed(state, byte);
        if (response != NULL) {
            return platform_uart_write(response);
        }
    }
    return true;
}