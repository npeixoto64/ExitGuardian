#include "platform/sensor.h"
#include "stm8l15x.h"
#include "sensor_events.h"

#ifndef STM8_UART_ENABLED
#error "Select the firmware UART profile"
#endif

bool platform_sensor_init(void)
{
    uint16_t remaining = 65535u;
    GPIO_Init(GPIOB, GPIO_Pin_4, GPIO_Mode_Out_PP_High_Slow);
    GPIO_Init(GPIOB, GPIO_Pin_0, GPIO_Mode_Out_PP_Low_Slow);
    GPIO_Init(GPIOB, GPIO_Pin_1 | GPIO_Pin_2 | GPIO_Pin_3, GPIO_Mode_In_FL_No_IT);
    GPIO_Init(GPIOC, GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_4, GPIO_Mode_In_FL_No_IT);
    GPIO_Init(GPIOD, GPIO_Pin_0, GPIO_Mode_In_FL_No_IT);
    GPIO_Init(GPIOA, GPIO_Pin_2, GPIO_Mode_In_FL_No_IT);
    GPIO_Init(GPIOA, GPIO_Pin_3, GPIO_Mode_In_PU_No_IT);
#if !STM8_UART_ENABLED
    GPIO_Init(GPIOC, GPIO_Pin_5 | GPIO_Pin_6, GPIO_Mode_Out_PP_Low_Slow);
    CLK_PeripheralClockConfig(CLK_Peripheral_USART1, DISABLE);
#endif
    GPIO_Init(GPIOB, GPIO_Pin_5 | GPIO_Pin_6, GPIO_Mode_Out_PP_Low_Fast);
    GPIO_Init(GPIOB, GPIO_Pin_7, GPIO_Mode_In_FL_No_IT);
    if (CLK_GetSYSCLKSource() != CLK_SYSCLKSource_HSI) {
        return false;
    }
    CLK_HSICmd(ENABLE);
    while (CLK_GetFlagStatus(CLK_FLAG_HSIRDY) == RESET) {
        if (--remaining == 0) {
            return false;
        }
    }
    CLK_SYSCLKDivConfig(CLK_SYSCLKDiv_1);
    CLK_PeripheralClockConfig(CLK_Peripheral_SPI1, ENABLE);
    SYSCFG_REMAPPinConfig(REMAP_Pin_SPI1Full, DISABLE);
    SPI_DeInit(SPI1);
    SPI_Init(SPI1, SPI_FirstBit_MSB, SPI_BaudRatePrescaler_16,
             SPI_Mode_Master, SPI_CPOL_Low, SPI_CPHA_1Edge,
             SPI_Direction_2Lines_FullDuplex, SPI_NSS_Soft, 0x07);
    SPI_Cmd(SPI1, ENABLE);
    stm8_events_init();
    return true;
}

void platform_led_set(bool enabled)
{
    if (enabled) {
        GPIO_SetBits(GPIOB, GPIO_Pin_0);
    } else {
        GPIO_ResetBits(GPIOB, GPIO_Pin_0);
    }
}

void platform_radio_select(bool selected)
{
    if (selected) {
        GPIO_ResetBits(GPIOB, GPIO_Pin_4);
    } else {
        GPIO_SetBits(GPIOB, GPIO_Pin_4);
    }
}

bool platform_radio_ready(void)
{
    return GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_7) == RESET;
}

void platform_radio_reset_pins(bool active)
{
    if (active) {
        SPI_Cmd(SPI1, DISABLE);
        GPIO_SetBits(GPIOB, GPIO_Pin_5);
        GPIO_ResetBits(GPIOB, GPIO_Pin_6);
    } else {
        GPIO_ResetBits(GPIOB, GPIO_Pin_5 | GPIO_Pin_6);
        SPI_Cmd(SPI1, ENABLE);
    }
}