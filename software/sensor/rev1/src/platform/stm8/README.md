# STM8 implementation

Target-only adapters belong here. The output adapter stores a byte in RAM for
debugger observation. `uart.c` implements reset-entry polling USART1 for the
user-confirmed PC5 TX / PC6 RX wiring and internal HSI. Public interfaces remain
under `include/platform/`; command parsing/service are portable application code.

## Register evidence

Sources: ST DS9178 Rev 4 pages 24-25 (pins), 27 (GPIO addresses), 30-31
(SYSCFG/CLK addresses), 34 (USART1 addresses); RM0031 Rev 15 pages 101
(divider), 103-105 (HSI and clock gate), 154 (remap), 548-553 (USART).

| Setting | Implementation |
|---|---|
| Clock source | Verify CLK_SCSR = 0x01 (reset HSI); set HSION, wait for HSIRDY |
| Clock rate | CLK_CKDIVR = 0, nominal 16 MHz; preserve factory HSI trim |
| Peripheral clock | CLK_PCKENR1 bit 5 enables USART1 |
| Pin route | SYSCFG_RMPCR1 bits 5:4 = 10, TX PC5 and RX PC6 |
| PC5 | Idle-high latch, push-pull output, fast output mode |
| PC6 | Input with pull-up, external interrupt disabled |
| Baud | USART_DIV = round(16000000 / 115200) = 139 = 0x008B |
| Baud write order | BRR2 = 0x0B first, then BRR1 = 0x08 |
| Frame | CR1 = 0, CR3 = 0: eight data bits, no parity, one stop, asynchronous |
| Mode | CR4/CR5 = 0, CR2 = 0x0C: TX/RX on, no UART interrupts/DMA |
| Receive | Read SR then DR when RXNE is set; reject OR/NF/FE/PE bytes |
| Transmit | Wait TXE before DR writes, then TC after final byte |

Nominal baud is 115107.91, divider-only error -0.07994%. HSI oscillator
tolerance is additional and must be checked on the actual board/environment.
Neither host tests nor this arithmetic verifies physical link reliability.

Initialization is intended immediately after reset. It fails if HSI is not the
selected clock or LSE owns PC5/PC6; it does not switch a running board away from
another clock or disrupt an RTC. HSI-ready and TX waits have finite 65535-poll
limits, not calibrated wall-clock timeouts. Main stops silently on initialization
or transmit failure; it cannot reliably report a UART fault over the same UART.
The host runner then times out. A reset is required after these fail-stop paths.

One nonblocking RX poll occurs each main-loop iteration. The fixed, short reply
uses blocking TX. Send only one outstanding request; pipelined input may overrun
and is deliberately rejected. Receive errors invalidate the line through a
subsequent LF, including when the damaged byte might itself have been LF.
There are no interrupts, DMA, ring buffers, allocation or background logs.

See `cmake/target-memory.md` for current allocation and unmeasured stack limits.

## Vendor integration

uart.c uses ST clock/GPIO/remap/USART APIs. The only direct typed register reads
are the LSE-enable precheck and atomic receive SR snapshot. USART_DeInit drains
stale initialization SR/DR; explicit APIs clear CR5 modes that DeInit omits.
stm8l15x_conf.h selects the22 applicable module headers and explicitly disables
vendor assertions. All vendor declarations/device definitions stay target-only.

stm8l_baud.c is independently authored arithmetic with standard integer types,
the sole hardware-free exception in this directory for native compilation.
See baud.md for valid ranges, upward ties and UT-005. It is compiled in the
application object library and in the driver archive for standalone consumers;
archive selection prevents duplicate definitions in production.

flash_ram.c reserves512 Flash load bytes only when selected and copies exactly
l_RAMCODE bytes to s_RAMCODE. RAM consumers must opt into STM8_FLASH_RAM,
initialize before calling, use a RAM buffer/caller and keep interrupts masked
until completion/recovery permits a Flash return. Do not invoke Flash APIs from
the UART application or program the link-only fixtures. Full preconditions and
static analysis: openspec/changes/integrate-stm8l-peripheral-drivers/ram-execution.md.