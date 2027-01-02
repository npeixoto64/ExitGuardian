#include "platform/uart.h"
#include "stm8l15x.h"

#define POLL_LIMIT 65535u

static bool wait_usart(USART_FLAG_TypeDef flag)
{
    uint16_t remaining = POLL_LIMIT;
    while (USART_GetFlagStatus(USART1, flag) == RESET) {
        if (--remaining == 0) {
            return false;
        }
    }
    return true;
}

bool platform_uart_init(void)
{
    uint16_t remaining = POLL_LIMIT;
    if (CLK_GetSYSCLKSource() != CLK_SYSCLKSource_HSI || (CLK->ECKCR & CLK_ECKCR_LSEON) != 0) {
        return false;
    }
    CLK_HSICmd(ENABLE);
    while (CLK_GetFlagStatus(CLK_FLAG_HSIRDY) == RESET) {
        if (--remaining == 0) {
            return false;
        }
    }
    CLK_SYSCLKDivConfig(CLK_SYSCLKDiv_1);
    CLK_PeripheralClockConfig(CLK_Peripheral_USART1, ENABLE);
    USART_DeInit(USART1);
    USART_Cmd(USART1, DISABLE);
    SYSCFG_REMAPPinConfig(REMAP_Pin_USART1TxRxPortC, ENABLE);
    GPIO_Init(GPIOC, GPIO_Pin_5, GPIO_Mode_Out_PP_High_Fast);
    GPIO_Init(GPIOC, GPIO_Pin_6, GPIO_Mode_In_PU_No_IT);
    USART_DMACmd(USART1, (USART_DMAReq_TypeDef)(USART_DMAReq_TX | USART_DMAReq_RX), DISABLE);
    USART_SmartCardCmd(USART1, DISABLE);
    USART_SmartCardNACKCmd(USART1, DISABLE);
    USART_HalfDuplexCmd(USART1, DISABLE);
    USART_IrDAConfig(USART1, USART_IrDAMode_Normal);
    USART_IrDACmd(USART1, DISABLE);
    USART_ITConfig(USART1, USART_IT_ERR, DISABLE);
    USART_Init(USART1, 115200UL, USART_WordLength_8b, USART_StopBits_1,
               USART_Parity_No, (USART_Mode_TypeDef)(USART_Mode_Tx | USART_Mode_Rx));
    USART_Cmd(USART1, ENABLE);
    return true;
}

UartReceive platform_uart_receive(uint8_t *byte)
{
    uint8_t status = USART1->SR;
    if ((status & USART_SR_RXNE) == 0) {
        return UART_IDLE;
    }
    *byte = USART_ReceiveData8(USART1);
    return (status & (USART_SR_OR | USART_SR_NF | USART_SR_FE | USART_SR_PE)) != 0
        ? UART_ERROR : UART_BYTE;
}

bool platform_uart_write(const char *text)
{
    while (*text != '\0') {
        if (!wait_usart(USART_FLAG_TXE)) {
            return false;
        }
        USART_SendData8(USART1, (uint8_t)*text++);
    }
    return wait_usart(USART_FLAG_TC);
}