#ifndef STM8_SENSOR_EVENTS_H
#define STM8_SENSOR_EVENTS_H

#include "platform/sensor.h"
#include "stm8l15x.h"

void stm8_events_init(void);
void stm8_events_resume(void);
void stm8_events_pause(void);
uint8_t stm8_interrupt_lock(void) __naked;
void stm8_interrupt_restore(uint8_t saved) __naked;
INTERRUPT_HANDLER(sensor_gdo_isr, 9);
INTERRUPT_HANDLER(sensor_reed_isr, 10);
INTERRUPT_HANDLER(sensor_button_isr, 11);
INTERRUPT_HANDLER(sensor_tick_isr, 25);

#endif