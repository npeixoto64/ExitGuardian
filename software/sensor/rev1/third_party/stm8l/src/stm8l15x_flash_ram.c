#if !defined (__SDCC_stm8)
#error "This RAM object requires SDCC STM8"
#endif
#define STM8L_RAM_OBJECT
#pragma codeseg RAMCODE
#include "stm8l15x_flash.c"