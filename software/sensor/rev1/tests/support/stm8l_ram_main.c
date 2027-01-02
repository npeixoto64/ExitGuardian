#include "stm8l15x.h"
#include "flash_ram.h"

void ram_power_path(void);
volatile void (*ram_link_anchor)(void);

void main(void)
{
    disableInterrupts();
    platform_flash_ram_init();
    ram_link_anchor = ram_power_path;
    for (;;) {
        nop();
    }
}