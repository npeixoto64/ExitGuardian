# STM8L051F3P6 driver inventory

## Review basis

Reviewed 2026-11-30 for task 1.3 / INS-006 / SWR-013. Baseline and archive
SHA256 are recorded in implementation-review.md. Enumerated all 28 `src/*.c`
members in `Libraries/STM8L15x_StdPeriph_Driver/` using Python `zipfile`,
reviewed function definitions/device notes and conditional compilation, and
compared them with the supplied DS9178 Rev 4 and RM0031 Rev 15 PDFs.

Select `STM8L05X_LD_VL`: upstream `inc/stm8l15x.h`, line 43 explicitly names
STM8L051xx3, and lines 163-173 select 16-bit near memory addressing. This is
not the STM8L15X_LD product selection. Generic headers and their permissive
parameter macros are not evidence of device or package availability.

References below use printed PDF pages, which match PDF page indexes plus one.
DS means DS9178 Rev 4; RM means RM0031 Rev 15. RM page 1 directs users to the
device datasheet for the final peripheral list. DS Table 1 (p10), block diagram
(p12), peripheral descriptions (pp13-21), pin table (pp24-25) and register map
(pp26-37) control this inventory.

## Complete module classification

Each row corresponds to exactly one `stm8l15x_<module>.c` archive member.
For applicable modules, all public functions in the paired vendor header are
required unless explicitly excluded below. Parameter/instance restrictions
are caller preconditions, not grounds to omit the remaining implementations.

| Module | Classification | Applicable hardware/API boundary and evidence |
|---|---|---|
| adc | applicable | ADC1; external channels 4, 11-18 and 22, plus internal VREFINT. No fast external channels or temperature sensor. DS pp18,24-25; RM sections 14.3.16-17 pp211-212. |
| aes | excluded | No AES accelerator. DS pp10,12,26-37; RM p1 confines AES to specified high-density products. |
| beep | applicable | BEEP output PA0, shared with SWIM/IR; 1/2/4 kHz. DS pp20,25. |
| clk | applicable | HSI, LSI, HSE, LSE, clock switching, gating, CCO and security functions. Only installed peripheral gates; oscillator pins constrain simultaneous peripheral use. DS pp16-17,24-25,30-31. |
| comp | excluded | Neither COMP1 nor COMP2 exists. RM p129 Figure 25 note 1; DS pp10,12,26-37. |
| dac | excluded | No DAC. DS pp10,12,26-37; RM section 15 p225 excludes STM8L05xxx. |
| dma | applicable | DMA1 channels 0-3; only ADC1, I2C1, SPI1, USART1, TIM2/3/4 requests and supported memory transfers. DS pp18,28-30; RM section 13. |
| exti | applicable | Interrupts on bonded GPIOs, with PA1 output-only restriction; no ports E-I. DS pp10,24-25,28; RM external interrupt/ITC chapters. |
| flash | applicable | All low-density Flash, EEPROM and option-byte APIs including all five IN_RAM declarations. 8 KiB Flash, 256-byte EEPROM; no high-density/far path. DS pp18,26,30,38; RM section 3; upstream flash.h low-density guard. |
| gpio | applicable | GPIOA PA0-3, GPIOB PB0-7, GPIOC PC0/1/4/5/6, GPIOD PD0. PA1 can be output only after reset-pin configuration. DS pp24-25,27. |
| i2c | applicable | I2C1 only, PC0 SDA / PC1 SCL; SMBus alert PC4. DS pp20,24,34-35; RM I2C chapter. |
| irtim | applicable | All five public IRTIM functions; PA0 output/high-sink, TIM2 CH1 carrier and TIM3 CH1 envelope. DS pp21,25,36; RM section 22 pp418-419. |
| itc | applicable | CPU condition code and software priorities for low-density interrupt vectors only. DS interrupt table; upstream itc.h and itc.c STM8L05X_LD_VL branches. No compiler-dependent entry point may be stubbed. |
| iwdg | applicable | Independent LSI-clocked watchdog, all five public functions. DS pp20,31. |
| lcd | excluded | No LCD controller. DS pp10,12,26-37. |
| pwr | applicable | PVD and low-power/wakeup controls. DS pp13-16,30; RM section 6 pp64-71. |
| rst | applicable | Reset flags and NRST/PA1 output configuration. DS pp24-25,30; RM reset chapter. |
| rtc | applicable | RTC calendar, alarm, wakeup, calibration, shift, subsecond and tamper register APIs; external output/input use must respect bonded pins and remapping. DS pp18,24-25,31-33; RM RTC chapter. |
| spi | applicable | SPI1 only; default PB4-7 or supported remap to PA2/3 and PC5/6. No SPI2 or Port F instance. DS pp20,24-25,33; RM SPI chapter. |
| syscfg | applicable | Remapping and RI switches/resistors, excluding TIM1 input-capture routing. DS pp19,30,37; RM section 11 pp129-157. See detailed constraints below. |
| tim1 | excluded | No advanced-control TIM1. DS section 3.10 p19 lists only TIM2, TIM3 and TIM4; DS map pp26-37. |
| tim2 | applicable | Two-channel 16-bit general-purpose timer including break, capture/compare, encoder, trigger, synchronization and DMA APIs. DS p19, pin table pp24-25, map pp35-36; RM general-purpose timer chapter. |
| tim3 | applicable | Two-channel 16-bit general-purpose timer; CH1 PB1 and CH2 PD0. Unbonded trigger routes are unavailable; internal trigger paths remain. DS pp19,24-25,35-36; RM general-purpose timer chapter. |
| tim4 | applicable | 8-bit basic timer and its synchronization/DMA APIs; no capture/compare channels. DS p19, map p36; RM basic timer chapter. |
| tim5 | excluded | No TIM5. DS section 3.10 p19 lists only TIM2, TIM3 and TIM4; DS map pp26-37. |
| usart | applicable | USART1 only, all public serial modes including synchronous, IrDA and smartcard. TX/RX require bonded remap, with PC5/6 selected by this project. No USART2/3. DS pp21,24-25,33-34; RM USART chapter. |
| wfe | applicable | Event wakeup for installed peripheral/interrupt sources only. DS low-power modes pp13-14 and register map p28; RM low-power/WFE descriptions. |
| wwdg | applicable | Window watchdog, all six public functions. DS p20, register map p31. |

Count: 22 applicable modules, 6 excluded modules, 28 total. Exclusions are
hardware-based, never based on compiler difficulty. Production linking and
static support checks are separate from physical validation.

## Shared-module function and parameter restrictions

- Exclude `ADC_TempSensorCmd` from the applicable public-function set: RM
  section 14.3.16 p211 explicitly states no temperature sensor on value-line
  devices. ADC selection and trigger register bit 5 must stay clear (RM
  pp221-222). External inputs are the ten bonded channels listed above, not
  every channel accepted by `IS_ADC_CHANNEL`. VREFINT is supported, but its
  factory calibration value is not supplied on this value line (RM p212).
- Exclude `SYSCFG_RITIMInputCaptureConfig`: it only writes RI_ICR1/RI_ICR2
  for absent TIM1 input captures. Both registers are unavailable on low-density
  devices (RM pp135-136), and DS p37 reserves 0x5431-0x5432.
- Keep `SYSCFG_RIDeInit` applicable, but adapt its unconditional RI_ICR1/ICR2
  writes for this device. The remaining switch/resistor resets are still
  required. Do not exclude the whole function to evade these changes.
- Keep `SYSCFG_RIAnalogSwitchConfig`, `SYSCFG_RIIOSwitchConfig` and
  `SYSCFG_RIResistorConfig` for implemented RI switches/resistors. DS p37
  lists IOSR1-4, ASCR1-2 and RCR. Restrict routes to bonded pins and implemented
  analog endpoints; no COMP, DAC or TIM1 destination is supported. ADC-controlled
  switches must remain software-cleared when ADC owns the input (RM p130).
- Remap parameters must refer to installed instances and bonded pins: no SPI2,
  USART3, Port F/G/I, absent TIM1/TIM5 requests or absent ADC external channels.
  The PC5/6 USART1 and TIM2 CH1/CH2 routes are specifically available on this
  20-pin low-density package (DS pp24-25; RM p156). Do not enable conflicting
  oscillator/peripheral routes simultaneously.
- CLK, DMA, EXTI, ITC, WFE and timer trigger selectors remain limited to
  installed peripherals and implemented interrupt/event sources. The vendor's
  broad enum validation is not a promise of availability on this part.
- All five `IN_RAM` Flash APIs remain required: `FLASH_PowerRunModeConfig`,
  `FLASH_GetPowerStatus`, `FLASH_ProgramBlock`, `FLASH_EraseBlock`, and
  `FLASH_WaitForLastOperation`. Their initialization/call/return paths are
  subject to tasks 3.1-3.4, not excluded by the UART-only production workload.
- `ITC_GetCPUCC` and the selected-device priority implementations remain
  required; intrinsic, interrupt and trap entry checks remain part of IT-011.

## Verification state

Task 1.3 document/source review is complete. INS-006 final build-input and
exported-definition comparison is NOT RUN until integration and IT-011.
Device-specific reset adaptations must be captured in the reproducible patches.
No source import, compile/link success, physical peripheral operation, RAM
execution or stack high-water measurement is established by this inventory.

Executed checks (2026-11-30): Python ZIP-member versus Markdown-row comparison
reported PASS, 28 unique matching modules, 22 applicable and 6 excluded.
`openspec validate integrate-stm8l-peripheral-drivers --strict` passed.