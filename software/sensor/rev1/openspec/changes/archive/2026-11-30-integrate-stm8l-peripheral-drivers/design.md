# Design: integrate-stm8l-peripheral-drivers

## Overview
Use STSW-STM8016 V1.6.2 (driver component V1.6.1) as a traceable,
locally adapted firmware dependency for STM8L051F3P6. Select
`STM8L05X_LD_VL`, retain application/platform interfaces, and implement the
UART adapter with ST drivers plus the existing bounded polling policies.
Preserve divisor 139 at 16 MHz / 115200 baud.

This design was implemented and verified on2026-11-30; execution evidence is
separate in implementation-review.md, ram-execution.md, uart-review.md and
test-plan.md. The future-tense sections retain the original design intent;
the implementation decisions below resolve their open details.

### Implemented decisions
- All22 applicable modules compile; AES, COMP, DAC, LCD, TIM1 and TIM5 are
  excluded by hardware inventory. IRTIM is present. Six reproducible patches
  include the separately owner-approved I2C divider-width fix.
- The application remains an OBJECT library with unchanged public interfaces.
  It now also compiles the independently authored hardware-free baud helper;
  the archive provides that same source for standalone USART consumers. Device
  headers and definitions do not propagate to the application or native tests.
- SDCC RAMCODE starts at0x0100; ordinary data ends by0x0100 when selected.
  s_RAMCODE/l_RAMCODE define copy destination/extent. An optional512-byte Flash
  reservation receives already-relocated bytes through pack_stm8l_ram.py.
  STM8_FLASH_RAM enables placement; callers must explicitly initialize and
  maintain the documented interrupt/buffer/return preconditions. IT-012 pins
  reviewed instructions and rejects real linked Flash-dependency/stack negatives.
- USART_Init uses quotient/remainder rounding with r >= baud-r (equivalent to
  the half-threshold below), rejects zero/out-of-range results before writes,
  and writes BRR2 then BRR1. USART_DeInit drains initial SR/DR; CR5 is cleared
  through explicit mode APIs. Runtime RX retains one typed SR snapshot.
- Production uses3419 Flash/6 static RAM bytes, no RAM image. A separately
  authorized real SVT-001 passed on2026-11-30; RAM support is static evidence,
  not physical erase/program validation. Stack high-water remains unmeasured.

## Architecture / module changes
Paths below are proposed implementation destinations, not files created here.

| Module | Responsibility | Change |
|---|---|---|
| `third_party/stm8l/` | Vendor sources, notices, provenance, and local patches | Add adapted driver sources and original-file hashes; separate SDCC and baud patches |
| `src/platform/stm8/` | Board configuration and UART policy | Replace UART internals; own target driver configuration and RAM-code initialization |
| `include/platform/uart.h` | Portable UART contract | Unchanged |
| `src/app/` and `include/app/` | Portable validation/application behavior | Unchanged |
| Firmware CMake branch | Target-only driver compilation and linking | Build all applicable modules into an SDCC archive, link only referenced members |
| Native CMake branch | Host tests with existing fakes | Add only a hardware-independent baud calculation test; no ST device headers |
| `tests/support/` | Target-only link fixtures | Add driver-symbol/compiler and RAM-execution harnesses, never flashed automatically |
| `tools/` and test documentation | Build/resource and traceability evidence | Extend existing checks narrowly to cover inventory, patches, symbols, and RAM areas |

### Vendor source ownership
Record the archive SHA256 during implementation and retain the exact package and
component versions. Keep the license PDF and existing source notices. Review the
actual bundled license before extracting sources into the dependency or
redistributing it; provenance is not proof of permission.

Use deterministic, ordered patches against the vendor baseline, with original
file hashes and a reproduction procedure. Compile checked-in adapted sources so
ordinary builds do not download or patch vendor code. Retain a separate patch
for the baud calculation and verify it reproduces the same resulting sources.
Do not alter unrelated third-party tooling or revive retired SWR-010/IT-009.

### Device inventory
The archive has 28 peripheral source modules: ADC, AES, BEEP, CLK, COMP, DAC,
DMA, EXTI, FLASH, GPIO, I2C, IRTIM, ITC, IWDG, LCD, PWR, RST, RTC, SPI,
SYSCFG, TIM1, TIM2, TIM3, TIM4, TIM5, USART, WFE, and WWDG.

The implementation inventory must classify every module and, where a module
spans multiple devices, its available instances/functions. The device product
description establishes ADC, DMA, GPIO, SPI, I2C, USART, RTC, two 16-bit timers,
one 8-bit timer, watchdogs, and beeper; device guards and the supplied DS9178 and
RM0031 are the controlling evidence. Do not infer availability from unguarded
base-address macros in the common header. AES, COMP, DAC, LCD, IRTIM and the
timer variants particularly need explicit availability decisions before the
source list is finalized. Unsupported peripheral instances remain excluded even
if their generic driver compiles. No exclusion may be based merely on an SDCC
port being difficult.

### Compiler adaptation
- Add an explicit SDCC STM8 compiler branch; do not impersonate Cosmic or IAR.
- Reconcile standard fixed-width types and `stdbool.h` with ST's legacy types,
  checking both header include orders. Keep portable public headers unchanged.
- Audit `NEAR`, `FAR`, `TINY`, `EEPROM`, `PointerAttr`, address casts, interrupt
  and trap declarations, CPU intrinsics, and assembly. Restrict claims to the
  configured medium memory model and this MCU; do not silently promise far
  addressing for devices above 64 KiB.
- Port `ITC_GetCPUCC` and interrupt entry points against SDCC's generated calling
  convention. Verify register return, stack balance, and interrupt return in
  generated assembly. No empty inline-assembly or constant-return substitutes.
- Keep target `stm8l15x_conf.h` and device definitions scoped to driver and
  platform targets. Do not propagate them to the application object library.
- Keep vendor parameter assertions policy explicit. Production can use the
  vendor's non-asserting mode; neither assertions nor assertion handlers may be
  used as an implicit remedy for unbounded waits in the UART adapter.

### Build strategy and link checks
Use the existing firmware-only CMake branch and SDCC flags. An explicitly listed
`stm8l_drivers` static library compiles every applicable module when firmware is
built, including those the application does not call. Keep the existing
application object-library boundary. Link the driver archive after its
consumers and verify transitive resolution with `sdar`/SDCC.

The project previously observed unresolved symbols with an application archive;
therefore archive ordering and resolution are an early IT-011 gate. Do not
resolve that by linking every peripheral object directly into production. If
SDCC cannot resolve the intended archive reliably, stop and revise this design
before claiming build support.

Treat selection as object/member granularity, not assumed function-level garbage
collection. Referencing one USART function can pull in other functions in that
member and their dependencies. Measure the actual map; do not assume all driver
functions fit simultaneously into 8 KiB or that unused functions disappear.
If necessary, split only the measured problematic objects through recorded
mechanical patches without changing APIs. The completeness check compares the
device inventory and exported definitions, with small per-module link fixtures
rather than a single all-functions firmware image.

### RAM-dependent driver operations
SWR-017 applies even though the production UART path does not use Flash writing.
Inventory all routines that require RAM under their documented modes, including
Flash block programming/erase, run-mode power control and status/wait operations
as applicable. Compiler annotations alone do not establish executable RAM code.

Design the port around separately linked RAM-code objects with RAM execution
addresses and an initialized load image in Flash. A target-local initialization
routine copies the complete linked extent before any RAM-dependent operation.
Use SDCC/linker-supported sections and symbols established by IT-012; never copy
arbitrary bytes of a function linked for Flash addresses. Include relocation,
absolute call targets, constants, compiler helper routines, and return paths in
ANA-002. If SDCC emits a Flash-resident arithmetic helper on a Flash-unavailable
path, provide an equivalent RAM-safe implementation or relocate that dependency.

Split always-Flash-safe operations from RAM-dependent objects as needed to avoid
allocating the RAM execution image merely by using an unrelated Flash API.
Preserve public vendor signatures, with documented one-time initialization and
operating preconditions. Calls that turn Flash off must be made from a RAM-safe
caller and return only to accessible memory; interrupt handlers/vectors and
interrupt enable state must be covered. The default UART application does not
invoke these routines or enable new interrupts.

The target-only harness links the full required RAM execution path with ordinary
data and the existing stack reservation. Analyze the initialization copy before
Flash becomes unavailable and restoration before return to Flash. Require
runtime code plus data below 0x0300 and load image inside 0x8000-0x9FFF. Section
names, copy symbols, and the final byte budget are implementation outputs of the
early link probe, not asserted here as already working. If this cannot fit or a
safe execution path cannot be demonstrated, SWR-017 and full-driver completion
remain blocked; do not silently omit those APIs.

IT-012 and ANA-002 establish link/placement support, not a physical erase/write
test. Exhaustive peripheral hardware testing is outside this change. Any future
Flash-write test needs a separately approved safe address range, firmware image,
recovery procedure, and hardware authorization; no such operation is authorized
by this plan.

## Diagrams
| Diagram source | Purpose | SWR IDs |
|---|---|---|
| [Driver integration](diagrams/driver-integration.puml) | Target/host dependency boundaries and separate link-only harness | SWR-003, SWR-013, SWR-014, SWR-015, SWR-017 |

The self-contained source is retained with this change; spec synchronization
does not consolidate it into architecture documentation. Rendering is optional
and any rendered output belongs under `build/`. No rendering is claimed.

## Interfaces
Retain `platform_uart_init`, `platform_uart_receive`, `platform_uart_write`,
`UartReceive`, and their existing bool/byte/string contracts. Valid pointers and
NUL-terminated transmit strings remain existing caller preconditions; no new
public error API is introduced.

### UART initialization
1. Inspect the current source through `CLK_GetSYSCLKSource` and reject non-HSI.
   Check the LSE enable bit using ST's typed register and named bit definition;
   LSE-ready alone is insufficient because an enabled oscillator may be starting.
2. Enable HSI with the vendor API, bound HSIRDY polling, and select divide-by-one
   without changing trim or switching an unrelated system clock.
3. Enable USART1's peripheral clock and disable USART operation while configuring.
   Avoid broad clock/GPIO deinitialization that disturbs unrelated peripherals.
4. Use `SYSCFG_REMAPPinConfig` for `REMAP_Pin_USART1TxRxPortC`. Verify its mask
   clears any conflicting PortA selection while preserving unrelated remap bits.
5. Configure PC5 idle-high push-pull/fast output and PC6 pull-up input with no
   external interrupt, preserving unrelated GPIO pins.
6. Reset/configure the USART's relevant control registers through vendor APIs,
   set 115200 8-N-1 asynchronous TX/RX, then enable the USART. Verify no residual
   synchronous, half-duplex, interrupt, DMA, or special-mode bits remain.

### Baud correction
Patch the computation called by ST's `USART_Init`; do not pass a fictitious baud
rate or overwrite BRR registers afterward in the platform adapter. Keep a small
private, hardware-independent calculation helper shared by the patched driver
and UT-005. It uses standard integer types and includes no device header.

For positive inputs whose rounded divisor is supported by USART, compute the
integer quotient and remainder, then increment the quotient when the remainder
is at least `baud / 2 + baud % 2`. This rounds ties upward without overflow from
adding half the baud rate to the clock. Check representability before narrowing
to the register width. The documented domain excludes zero baud and unachievable
baud/clock pairs; out-of-domain helper input reports rejection without division
by zero. The vendor-facing behavior for invalid inputs remains within its
existing caller preconditions rather than adding a new USART public API.

At 16000000/115200, the quotient is 138 and remainder 102400, so the result is
139. Preserve ST's BRR2-before-BRR1 write order and verify the resulting 0x0B/0x08
bytes. No floating point is needed. The helper is private port code, not a new
application service.

### Receive and transmit
Read USART SR once using ST's typed register definition to capture RXNE and
OR/NF/FE/PE consistently before `USART_ReceiveData8` consumes DR. There is no
vendor API for an atomic full-status snapshot; a narrowly scoped typed read
preserves the existing semantics better than separate flag reads. No local
numeric register addresses are retained. Do not replace SR-then-DR clearing
semantics with a generic flag-clear call.

With RXNE clear, return UART_IDLE immediately. With a received byte, return
UART_ERROR if the snapshot contains any receive error, otherwise UART_BYTE.
Keep the parser's invalidate-through-LF behavior and the service's fail-stop
handling unchanged. Poll `USART_GetFlagStatus` for TXE/TC within the existing
65535-check bound, use `USART_SendData8`, and check TC even for an empty string.

## Hardware dependencies
| Peripheral / hardware | Usage | Host-test strategy |
|---|---|---|
| HSI/CLK and SYSCFG | 16 MHz source, gates, PC5/PC6 route | Source/generated-code analysis; physical UART smoke test |
| GPIOC | PC5 TX, PC6 RX electrical configuration | Inspection of named vendor modes and retained unrelated bits |
| USART1 | Polling receive/transmit | Existing service fake, arithmetic UT, generated-code review; SVT-001 |
| FLASH/RAM | Vendor programming and power routines | Target-only linking and static execution-path analysis, no host MMIO |
| Interrupt controller and CPU | Compiler-specific library support | Target-only fixtures and assembly inspection, no new production ISR |
| Remaining applicable peripherals | Available library modules | Compile/symbol inventory; no claim of exhaustive physical testing |

## Timing and concurrency
- UART remains a single-threaded polling path with no DMA, ISR, buffer, or dynamic
  allocation added. One request may be outstanding; pipelining is not enabled.
- Keep at most 65535 readiness reads per wait. Vendor call overhead changes
  elapsed time, so the bound is not a calibrated duration.
- Driver-wide waits outside the migrated UART retain their documented vendor
  preconditions; this change does not promise a redesign of every polling API.
- Audit CPU intrinsics and interrupt declarations without enabling their use in
  production. RAM operations require explicit interrupt-safety preconditions.
- Initialization failure and transmit failure keep the existing fail-stop state;
  the UART cannot reliably report its own failure over the same channel.

## Resource impact
- Flash: measure linked bytes, archive members, and arithmetic helpers after
  migration. Entire firmware, startup/vectors, constants, and any required RAM
  load image must fit 0x8000-0x9FFF. No measured size is claimed in this plan.
- RAM: ordinary static data plus any enabled RAM-code runtime allocation must
  fit 0x0001-0x02FF. Preserve 0x0300-0x03FF for stack; analyze deeper vendor call
  chains. Map checks do not establish runtime stack high-water safety.
- CPU: setup arithmetic is integer-only; extra vendor calls can increase poll
  cost. USART bitrate remains the agreed divisor independent of software call
  overhead.
- Power: preserve HSI trim and existing LSE/non-HSI checks. Merely linking a
  driver must not enable its peripheral or alter low-power state.

## Error handling
Fail build verification on missing modules/symbols, unsupported compiler paths,
patch mismatches, forbidden memory ranges, or incomplete RAM placement. Fail
license/provenance inspection before vendor integration if permissions are
unresolved. Preserve UART failure return values and service behavior. Record
unavailable hardware tests as NOT RUN and do not reuse the old image's PASS.

## Testability
UT-005 executes the same pure arithmetic helper used by production; it does not
compile the ST register headers on the host or duplicate the formula as the
implementation under test. Existing UT-004/IT-010 continue to exercise portable
parser/service behavior using existing fakes. Extend their boundary cases only
where necessary. Native CTest must not invoke SDCC, firmware link probes, or
hardware access.

Run driver and RAM link fixtures as explicit target-build checks, separate from
native integration selection. Use source plus generated-code analysis for UART
register sequencing, polling limits, and assembly semantics. This is deliberate
coverage separation: simulated service success cannot prove adapter MMIO or
physical serial operation. SVT-001 is the required end-to-end target regression.

## Alternatives considered
- Keep custom UART register programming: rejected because migration to ST APIs
  is an explicit goal.
- Use unmodified ST baud truncation or a compensating fake baud request: rejected
  because divisor 139 and a documented accuracy correction are confirmed.
- Import a community SDCC fork instead: rejected as the baseline; use the
  supplied official release and auditable local adaptations.
- Link all peripheral objects into production: rejected because compile coverage
  and runtime footprint are separate concerns on an 8 KiB device.
- Remove RAM annotations or leave difficult routines stubbed: rejected because
  it does not satisfy full applicable-driver support.
- Host-compile the complete vendor library with simulated MMIO: rejected because
  it violates the existing native/target isolation boundary.

## Requirement quality review
SWR-012 through SWR-017 have unique, unused IDs, SHALL statements, measurable
acceptance scenarios, and linked verification cases. Existing foundation
requirements are retained; SWR-010 and IT-009 remain retired. Detailed criteria
live in spec scenarios so they survive synchronization.

## Remaining execution gates
License permissions, final device/function inventory, SDCC archive behavior,
RAM section/copy feasibility and budget, and target UART operation need execution
evidence. They are sequenced early in tasks and are not waived by planning
completion. An infeasible RAM port or licensing constraint requires a design or
scope decision before implementation is marked complete.