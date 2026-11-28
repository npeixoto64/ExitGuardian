#include "platform/uart.h"

#define REGISTER8(address) (*(volatile uint8_t *)(address))
#define PC_ODR REGISTER8(0x500a)
#define PC_DDR REGISTER8(0x500c)
#define PC_CR1 REGISTER8(0x500d)
#define PC_CR2 REGISTER8(0x500e)
#define SYSCFG_RMPCR1 REGISTER8(0x509e)
#define CLK_CKDIVR REGISTER8(0x50c0)
#define CLK_ICKCR REGISTER8(0x50c2)
#define CLK_PCKENR1 REGISTER8(0x50c3)
#define CLK_ECKCR REGISTER8(0x50c6)
#define CLK_SCSR REGISTER8(0x50c7)
#define USART_SR REGISTER8(0x5230)
#define USART_DR REGISTER8(0x5231)
#define USART_BRR1 REGISTER8(0x5232)
#define USART_BRR2 REGISTER8(0x5233)
#define USART_CR1 REGISTER8(0x5234)
#define USART_CR2 REGISTER8(0x5235)
#define USART_CR3 REGISTER8(0x5236)
#define USART_CR4 REGISTER8(0x5237)
#define USART_CR5 REGISTER8(0x5238)

#define PC5_TX 0x20
#define PC6_RX 0x40
#define HSI_SOURCE 0x01
#define HSI_ENABLE 0x01
#define HSI_READY 0x02
#define LSE_ENABLE 0x04
#define USART_CLOCK 0x20
#define USART_REMAP_MASK 0x30
#define USART_REMAP_PC5_PC6 0x20
#define USART_DISABLE 0x20
#define USART_TX_RX_ENABLE 0x0c
#define USART_TX_EMPTY 0x80
#define USART_TX_COMPLETE 0x40
#define USART_RX_READY 0x20
#define USART_RX_ERRORS 0x0f
#define POLL_LIMIT 65535u

static bool wait_set(volatile uint8_t *reg, uint8_t mask)
{
    uint16_t remaining = POLL_LIMIT;
    while ((*reg & mask) == 0) {
        if (--remaining == 0) {
            return false;
        }
    }
    return true;
}

bool platform_uart_init(void)
{
    if (CLK_SCSR != HSI_SOURCE || (CLK_ECKCR & LSE_ENABLE) != 0) {
        return false;
    }
    CLK_ICKCR |= HSI_ENABLE;
    if (!wait_set(&CLK_ICKCR, HSI_READY)) {
        return false;
    }
    CLK_CKDIVR = 0;
    CLK_PCKENR1 |= USART_CLOCK;
    USART_CR1 = USART_DISABLE;
    USART_CR2 = 0;
    SYSCFG_RMPCR1 = (SYSCFG_RMPCR1 & (uint8_t)~USART_REMAP_MASK) | USART_REMAP_PC5_PC6;
    PC_ODR |= PC5_TX;
    PC_DDR = (PC_DDR & (uint8_t)~PC6_RX) | PC5_TX;
    PC_CR1 |= PC5_TX | PC6_RX;
    PC_CR2 = (PC_CR2 & (uint8_t)~PC6_RX) | PC5_TX;
    USART_CR3 = 0;
    USART_CR4 = 0;
    USART_CR5 = 0;
    USART_BRR2 = 0x0b;
    USART_BRR1 = 0x08;
    USART_CR1 = 0;
    USART_CR2 = USART_TX_RX_ENABLE;
    return true;
}

UartReceive platform_uart_receive(uint8_t *byte)
{
    uint8_t status = USART_SR;
    if ((status & USART_RX_READY) == 0) {
        return UART_IDLE;
    }
    *byte = USART_DR;
    return (status & USART_RX_ERRORS) != 0 ? UART_ERROR : UART_BYTE;
}

bool platform_uart_write(const char *text)
{
    while (*text != '\0') {
        if (!wait_set(&USART_SR, USART_TX_EMPTY)) {
            return false;
        }
        USART_DR = (uint8_t)*text++;
    }
    return wait_set(&USART_SR, USART_TX_COMPLETE);
}