#include "platform/sensor.h"
#include "stm8l15x.h"

static uint32_t started;
static uint8_t phase;

void platform_battery_cancel(void)
{
    if (phase != 0) {
        ADC_Cmd(ADC1, DISABLE);
        ADC_VrefintCmd(DISABLE);
        CLK_PeripheralClockConfig(CLK_Peripheral_ADC1, DISABLE);
        phase = 0;
    }
}

bool platform_battery_start(uint32_t now)
{
    if (phase != 0 || GPIO_ReadOutputDataBit(GPIOB, GPIO_Pin_0) != RESET ||
        GPIO_ReadOutputDataBit(GPIOB, GPIO_Pin_4) == RESET) {
        return false;
    }
    started = now;
    phase = 1;
    CLK_PeripheralClockConfig(CLK_Peripheral_ADC1, ENABLE);
    ADC_DeInit(ADC1);
    ADC_Init(ADC1, ADC_ConversionMode_Single, ADC_Resolution_12Bit, ADC_Prescaler_2);
    ADC_SamplingTimeConfig(ADC1, ADC_Group_FastChannels, ADC_SamplingTime_192Cycles);
    ADC_Cmd(ADC1, ENABLE);
    ADC_DMACmd(ADC1, DISABLE);
    ADC_ChannelCmd(ADC1, ADC_Channel_Vrefint, ENABLE);
    ADC_VrefintCmd(ENABLE);
    return true;
}

PlatformResult platform_battery_poll(uint32_t now, uint16_t *sample)
{
    uint32_t elapsed = (uint32_t)(now - started);
    uint16_t value;
    if (phase == 0 || sample == 0 || elapsed > 10UL) {
        platform_battery_cancel();
        return PLATFORM_ERROR;
    }
    if (phase == 2 && ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) != RESET) {
        value = ADC_GetConversionValue(ADC1);
        platform_battery_cancel();
        if (value == 0 || value > 4095u) {
            return PLATFORM_ERROR;
        }
        *sample = value;
        return PLATFORM_DONE;
    }
    if (elapsed >= 10UL) {
        platform_battery_cancel();
        return PLATFORM_ERROR;
    }
    if (phase == 1 && elapsed >= 5UL) {
        ADC_SoftwareStartConv(ADC1);
        phase = 2;
    }
    return PLATFORM_PENDING;
}