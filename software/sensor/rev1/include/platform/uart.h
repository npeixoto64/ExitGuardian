#ifndef PLATFORM_UART_H
#define PLATFORM_UART_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    UART_IDLE,
    UART_BYTE,
    UART_ERROR
} UartReceive;

bool platform_uart_init(void);
UartReceive platform_uart_receive(uint8_t *byte);
bool platform_uart_write(const char *text);

#endif