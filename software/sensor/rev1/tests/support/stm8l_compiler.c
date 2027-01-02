#ifdef STANDARD_HEADERS_FIRST
#include <stdint.h>
#include <stdbool.h>
#endif
#include "stm8l15x.h"
#include <stdint.h>
#include <stdbool.h>

typedef char pointer_width_must_be_two[(sizeof(void *) == 2) ? 1 : -1];
typedef char integer_width_must_be_four[(sizeof(uint32_t) == 4) ? 1 : -1];

volatile uint8_t compiler_fixture_status;
volatile bool compiler_fixture_ready;

INTERRUPT_HANDLER(compiler_fixture_irq, 25)
{
    compiler_fixture_status++;
}

INTERRUPT_HANDLER_TRAP(compiler_fixture_trap)
{
    compiler_fixture_status++;
}

void compiler_fixture_intrinsics(void)
{
    disableInterrupts();
    enableInterrupts();
    sim();
    rim();
    nop();
    trap();
    wfi();
    wfe();
    halt();
}

void main(void)
{
    compiler_fixture_status = ITC_GetCPUCC();
    compiler_fixture_ready = true;
    for (;;) {
        nop();
    }
}