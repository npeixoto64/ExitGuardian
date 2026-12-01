#include "sensor_events.h"

static volatile PlatformInputs captured;
static volatile bool timer_running;

uint8_t stm8_interrupt_lock(void) __naked
{
    __asm
        push cc
        sim
        pop a
        ret
    __endasm;
}

void stm8_interrupt_restore(uint8_t saved) __naked
{
    (void)saved;
    __asm
        push a
        pop cc
        ret
    __endasm;
}

void stm8_events_resume(void)
{
    CLK_SYSCLKDivConfig(CLK_SYSCLKDiv_1);
    if (!timer_running) {
        TIM4_SetCounter(0);
        TIM4_ClearITPendingBit(TIM4_IT_Update);
        timer_running = true;
        TIM4_Cmd(ENABLE);
    }
}

void stm8_events_pause(void)
{
    TIM4_Cmd(DISABLE);
    TIM4_ClearITPendingBit(TIM4_IT_Update);
    timer_running = false;
}

static void capture_reed(void)
{
    EXTI_ClearITPendingBit(EXTI_IT_Pin2);
    captured.reed.high = GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_2) != RESET;
    captured.reed.edge_tick = captured.tick;
    ++captured.reed.generation;
}

static void capture_button(void)
{
    EXTI_ClearITPendingBit(EXTI_IT_Pin3);
    captured.button.high = GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_3) != RESET;
    captured.button.edge_tick = captured.tick;
    ++captured.button.generation;
}

static void capture_gdo(void)
{
    EXTI_ClearITPendingBit(EXTI_IT_Pin1);
    captured.gdo_high = GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1) != RESET;
    if (captured.gdo_high) {
        ++captured.gdo_rises;
    } else {
        ++captured.gdo_falls;
    }
}

void platform_inputs_snapshot(PlatformInputs *inputs)
{
    uint8_t saved = stm8_interrupt_lock();
    if (EXTI_GetITStatus(EXTI_IT_Pin2) != RESET) {
        capture_reed();
    }
    if (EXTI_GetITStatus(EXTI_IT_Pin3) != RESET) {
        capture_button();
    }
    if (EXTI_GetITStatus(EXTI_IT_Pin1) != RESET) {
        capture_gdo();
    }
    *inputs = captured;
    stm8_interrupt_restore(saved);
}

void platform_inputs_rearm(PlatformInputs *inputs)
{
    uint8_t saved = stm8_interrupt_lock();
    capture_reed();
    capture_button();
    *inputs = captured;
    stm8_interrupt_restore(saved);
}

#if !STM8_UART_ENABLED
bool platform_sensor_sleep(const PlatformInputs *observed, bool timed)
{
    uint8_t saved = stm8_interrupt_lock();
    bool stale = observed->reed.generation != captured.reed.generation ||
                 observed->button.generation != captured.button.generation ||
                 observed->gdo_rises != captured.gdo_rises ||
                 observed->gdo_falls != captured.gdo_falls ||
                 EXTI_GetITStatus(EXTI_IT_Pin1) != RESET ||
                 EXTI_GetITStatus(EXTI_IT_Pin2) != RESET ||
                 EXTI_GetITStatus(EXTI_IT_Pin3) != RESET ||
                 (timed && observed->tick != captured.tick);
    if (stale) {
        stm8_interrupt_restore(saved);
        return false;
    }
    if (timed) {
        /* An interrupt between restore and wfi is serviced first; the running tick bounds the sleep to 1 ms. */
        stm8_interrupt_restore(saved);
        wfi();
        return true;
    }
    /* Interrupts stay masked: a pending EXTI flag makes HALT a no-op, then the ISR runs on restore. */
    stm8_events_pause();
    halt();
    stm8_interrupt_restore(saved);
    return true;
}
#endif

void stm8_events_init(void)
{
    uint8_t saved = stm8_interrupt_lock();
    captured.tick = 0;
    captured.reed.generation = 0;
    captured.button.generation = 0;
    captured.gdo_rises = 0;
    captured.gdo_falls = 0;
    captured.gdo_high = GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1) != RESET;
    EXTI_SetHalfPortSelection(EXTI_HalfPort_B_LSB, DISABLE);
    EXTI_SetPinSensitivity(EXTI_Pin_1, EXTI_Trigger_Rising_Falling);
    EXTI_SetPinSensitivity(EXTI_Pin_2, EXTI_Trigger_Rising_Falling);
    EXTI_SetPinSensitivity(EXTI_Pin_3, EXTI_Trigger_Rising_Falling);
    GPIO_ExternalPullUpConfig(GPIOA, GPIO_Pin_3, ENABLE);
    GPIOA->CR2 |= GPIO_Pin_2 | GPIO_Pin_3;
    GPIOB->CR2 |= GPIO_Pin_1;
    capture_reed();
    capture_button();
    EXTI_ClearITPendingBit(EXTI_IT_Pin1);
    CLK_PeripheralClockConfig(CLK_Peripheral_TIM4, ENABLE);
    TIM4_DeInit();
    TIM4_TimeBaseInit(TIM4_Prescaler_128, 124);
    TIM4_UpdateRequestConfig(TIM4_UpdateSource_Regular);
    TIM4_GenerateEvent(TIM4_EventSource_Update);
    TIM4_ClearITPendingBit(TIM4_IT_Update);
    TIM4_ITConfig(TIM4_IT_Update, ENABLE);
    timer_running = false;
    stm8_events_resume();
    stm8_interrupt_restore(saved);
}

INTERRUPT_HANDLER(sensor_gdo_isr, 9)
{
    stm8_events_resume();
    capture_gdo();
}

INTERRUPT_HANDLER(sensor_reed_isr, 10)
{
    stm8_events_resume();
    capture_reed();
}

INTERRUPT_HANDLER(sensor_button_isr, 11)
{
    stm8_events_resume();
    capture_button();
}

INTERRUPT_HANDLER(sensor_tick_isr, 25)
{
    TIM4_ClearITPendingBit(TIM4_IT_Update);
    ++captured.tick;
}