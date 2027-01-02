#include "stm8l15x.h"

#pragma codeseg RAMCODE

uint8_t ram_program_buffer[64];
volatile FLASH_Status_TypeDef ram_operation_status;
volatile FLASH_PowerStatus_TypeDef ram_power_status;

static void ram_wait_accessible(FLASH_MemType_TypeDef memory_type)
{
    uint16_t remaining = 65535;
    ram_operation_status = FLASH_WaitForLastOperation(memory_type);
    while (remaining != 0) {
        if ((FLASH->IAPSR & FLASH_IAPSR_HVOFF) != 0) {
            return;
        }
        remaining--;
    }
    for (;;) {
        nop();
    }
}

void ram_program_path(uint16_t block, FLASH_MemType_TypeDef memory_type)
{
    FLASH_ProgramBlock(block, memory_type, FLASH_ProgramMode_Standard, ram_program_buffer);
    ram_wait_accessible(memory_type);
}

void ram_erase_path(uint16_t block, FLASH_MemType_TypeDef memory_type)
{
    FLASH_EraseBlock(block, memory_type);
    ram_wait_accessible(memory_type);
}

void ram_power_path(void)
{
    uint8_t remaining = 64;
    FLASH_PowerRunModeConfig(FLASH_Power_IDDQ);
    ram_power_status = FLASH_GetPowerStatus();
    FLASH_PowerRunModeConfig(FLASH_Power_On);
    while (remaining != 0) {
        nop();
        remaining--;
    }
}