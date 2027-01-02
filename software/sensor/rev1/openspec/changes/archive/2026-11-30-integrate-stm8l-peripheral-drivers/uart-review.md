# INS-007 and ANA-003 UART review

2026-11-30, SDCC 4.2.0 #13081, medium model, size optimization. Commands:
`cmake --build --preset firmware --target firmware`,
`python3 tools/check_firmware.py build/firmware/firmware.ihx --map
build/firmware/firmware.map`, `python3 tools/check_stm8l_uart.py`.
All exit zero. Retained source/assembly identities, image and map:
build/evidence/ana-003-20261130T114429Z-a442363f/. Intermediate production
size: 3419 Flash bytes, 6 static RAM bytes, no RAMCODE/load reservation.
This is source/generated-code evidence, not a physical UART result.

## Initialization effects

CLK_GetSYSCLKSource reads SCSR and the adapter rejects anything except HSI.
The typed ECKCR/LSEON read rejects an enabled LSE, not merely a ready LSE.
CLK_HSICmd only changes HSIEN in ICKCR; no deinitialization or trim/calibration
API is called. The HSIRDY path reads ICKCR once per CLK_GetFlagStatus query.
The generated counter starts at 0xffff, queries before decrement and exits on
the 65535th failed query. No oscillator switching or unbounded ready wait is
introduced. CKDIVR is assigned zero and USART1 clock bit 0x20 in PCKENR1 is set,
preserving other peripheral gates.

SYSCFG_REMAPPinConfig receives 0x012c: register index one, mask
((0x2c << 4) truncated to byte) | 0x0f = 0xcf, followed by OR 0x20. Assembly
reads/writes 0x509e, preserving non-USART remap fields. GPIO_Init receives
GPIOC=0x500a, pin0x20/mode0xf0 and pin0x40/mode0x40. It sets TX ODR high
before DDR output, enables push-pull/fast output, configures RX input pull-up
without interrupt, and masks only the selected pins in each register. Final
GPIO bits match the original adapter; vendor initialization temporarily clears
the selected CR2 bits before establishing their requested modes.

USART_DeInit resets CR1-4 and BRRs, then USART_Cmd disables the peripheral
while configuration is applied. DeInit also reads SR then DR to drain stale
initialization status; this is intentional vendor reset behavior before any
valid application receive window. It does not replace normal receive sampling.
CR5 is not reset by DeInit: explicit APIs clear DMA bits0xc0, smart-card0x20,
NACK0x10, half-duplex0x08, IrDA low-power0x04, IrDA enable0x02 and error
interrupt0x01. These are finite register operations; their selected paths do
not wait for hardware. Final CR1=0, CR2=0x0c, CR3=CR4=CR5=0. No DMA,
synchronous, special-mode or interrupt bit remains enabled. Public headers
and validation-service APIs are unchanged; duplicate numeric register mapping
has been removed from the UART adapter.

## Baud path

CLK_GetClockFreq uses HSI_VALUE=16000000 and divider-table index zero = one.
Its table lookup and integer division run while Flash is available. USART_Init
calls the project stm8l_baud_divisor before register changes. UT-005 uses this
same source, not a copied vendor calculation; its 64-bit reference establishes
139 for 16000000/115200. The quotient is 138, remainder102400; comparing
remainder against baud-remainder=12800 increments it. The helper avoids overflow
over its documented full uint32_t input domain and validates 16..65535.

USART_Init assembly first computes pointer+3, masks high-byte0xf0 and
low-byte0x0f and stores BRR2. It then computes pointer+2 and divides the 16-bit
value by16 before storing BRR1. Thus divisor0x008b yields BRR2=0x0b then
BRR1=0x08. There is no adapter override. The separate DeInit reset also writes
BRR2 before BRR1. SDCC's finite integer division/modulo helpers add setup cost,
not hardware waits; they do not change the polling-read bound.

## Receive, transmit and failures

Generated receive code loads 0x5230 once into A, saves it on stack, tests0x20,
and returns idle without a DR call when RXNE is clear. Otherwise the vendor
ReceiveData8 reads pointer+1 (DR) once; the saved SR is tested with0x0f, returning
error for OR/NF/FE/PE or byte otherwise. No extra status query or generic clear
operation is substituted. Error-byte delivery and parser discard-until-LF
semantics remain intact.

wait_usart starts its 16-bit counter at65535, calls USART_GetFlagStatus exactly
once per iteration and decrements only on RESET. The non-SBK path used for
TXE/TC reads SR once with no internal hardware wait. A failed 65535th query
returns false. SendData8 writes DR once after TXE succeeds. End-of-string,
including initially empty strings, tail-jumps to the TC wait using flag0x0040;
TXE uses0x0080. Timing remains a read-count bound, not a calibrated timeout.

Main's initialization/write-failure fail-stop and the portable parser/service
remain unchanged. Native service tests prove simulated propagation, not physical
UART errors. The new source and generated code satisfy INS-007/ANA-003;
fresh SVT-001 on this exact migrated image remains a mandatory separate gate.