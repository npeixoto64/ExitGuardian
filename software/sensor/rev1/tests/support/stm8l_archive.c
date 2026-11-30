#include "stm8l15x.h"

void main(void)
{
    USART_Init(USART1, 115200, USART_WordLength_8b, USART_StopBits_1,
               USART_Parity_No, USART_Mode_Tx | USART_Mode_Rx);
    for (;;) {
        nop();
    }
}