#include <stdint.h>
#include "flash_ram.h"

const uint8_t platform_flash_ram_load[512] = {0};

void platform_flash_ram_init(void) __naked
{
    __asm
        .globl s_RAMCODE
        .globl l_RAMCODE
        ldw x, #l_RAMCODE
        tnzw x
        jreq 00002$
    00001$:
        ld a, (_platform_flash_ram_load - 1, x)
        ld (s_RAMCODE - 1, x), a
        decw x
        jrne 00001$
    00002$:
        ret
    __endasm;
}