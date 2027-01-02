# Change Proposal: integrate-stm8l-peripheral-drivers

## Problem / Motivation
The firmware currently implements USART1 using local register definitions and
direct register access. The project needs ST's peripheral drivers for the
STM8L051F3P6, usable with SDCC, and a UART adapter implemented through those
drivers while preserving the existing application interface and behavior.

The supplied `vendor-downloads/stsw-stm8016.zip` identifies itself as official
STSW-STM8016 package V1.6.2, dated 30 September 2014, containing peripheral
driver component V1.6.1. Its device selection explicitly supports STM8L051x3
through `STM8L05X_LD_VL`. The release documents Cosmic, Raisonance, and IAR
toolchains; its compiler guard rejects SDCC without adaptation.

## Scope
### In scope
- Integrate all ST peripheral drivers applicable to STM8L051F3P6 from this
  release. Establish a device-specific inventory against ST documentation,
  distinguishing applicable modules from peripherals present only on other
  devices in the package.
- Preserve upstream provenance, version information, license notices, and a
  reproducible record of local changes. Review the included MCD-ST Liberty SW
  License Agreement V2 before incorporating or redistributing vendor sources;
  the full license terms have not yet been reviewed.
- Adapt compiler-dependent declarations, intrinsics, assembly, address handling,
  and required RAM-executed routines for the project's SDCC configuration.
  Include Flash-driver execution requirements in the design rather than treating
  compilation alone as sufficient support.
- Compile-check every applicable driver in the target build. Keep the vendor
  dependency target-only and arrange linking so unused drivers do not consume
  firmware resources unnecessarily.
- Replace the register-level internals of `src/platform/stm8/uart.c` with ST's
  USART, clock, GPIO, and pin-remapping APIs while retaining the public
  `platform_uart_*` interface and portable application behavior.
- Preserve internal HSI operation at nominal 16 MHz, USART1 on PC5 TX / PC6 RX,
  115200 baud, 8-N-1, and polling operation. Retain reset-entry initialization
  checks, bounded readiness/transmit waits, receive-error handling, and final
  transmit-complete behavior in the platform adapter.
- Preserve the existing baud accuracy with a documented rounding correction to
  the vendor baud calculation: divisor 139 at nominal 16 MHz, approximately
  115107.91 baud and -0.07994% divider error. ST's unmodified calculation truncates
  to 138, approximately 115942.03 baud and +0.64412% error. These figures exclude
  HSI oscillator tolerance.
- Verify compiler compatibility, baud arithmetic, native/target build isolation,
  linked memory usage, and affected application regressions. Re-run the existing
  UART smoke validation on the migrated firmware with separately authorized
  hardware access, retaining traceable evidence.

### Out of scope
- Support for other MCU families or peripherals absent from STM8L051F3P6.
- Migration to a different compiler or replacement of the project build system.
- New application features, changes to the validation protocol or public platform
  interfaces, and conversion of UART to interrupt-driven or DMA operation.
- Automatic flashing, reset, or physical serial access during builds or host tests.
- Claims of exhaustive on-target validation of every peripheral from compile
  checks or the UART smoke test. Driver-specific execution risks and any remaining
  verification gaps must be explicit in subsequent planning and evidence.

## Affected requirements
| Requirement ID | Summary | Change type |
|---|---|---|
| SWR-001 | Source ownership and hardware-interface boundaries remain distinct; document vendor and adaptation ownership. | Retained |
| SWR-002 | SDCC firmware image and resource evidence remain valid with the vendor dependency. | Retained |
| SWR-003 | Native tests remain independent of SDCC and STM8 register/interrupt sources. | Retained |
| SWR-009 | Driver integration and UART regression results require traceable evidence. | Retained |
| SWR-011 | Preserve the existing target UART smoke-handler behavior during driver migration. | Retained |

New requirements for driver availability, SDCC compatibility, and preserved baud
accuracy will be defined in the specification delta. Allocate permanent IDs only
after checking the existing and retired ID inventory; do not reuse SWR-010.
Existing UT-004, IT-010, IT-001, IT-002, ANA-001, and SVT-001 are relevant
regression or analysis anchors. New verification cases and exact coverage belong
in the subsequent test plan.

## Risks and constraints
- Hardware: Library-wide peripheral definitions do not establish availability
  on this device or package. Verify module applicability and the PC5/PC6 remap.
  Preserve status/data access ordering and error semantics in the UART adapter.
- Timing: Vendor APIs must not introduce unbounded waits into the existing UART
  behavior. Test the rounding correction at the configured clock and relevant
  arithmetic boundaries. The polling budget is not a calibrated time limit.
- RAM/Flash: The MCU has 8 KiB Flash and 1 KiB RAM, with the existing build
  reserving 256 bytes for stack. Library linking granularity and arithmetic
  helpers may increase image size. Flash operations requiring RAM execution
  need correct placement, copying, and execution dependencies; removing a
  compiler qualifier is not a valid substitute. Linker evidence alone does not
  prove runtime stack safety.
- Power: Preserve factory HSI trim and the existing refusal to disrupt another
  clock source or an LSE use of the UART pins. Adding drivers must not implicitly
  enable unused peripherals or alter application low-power behavior.
- Compatibility: SDCC is a local port, not an upstream-supported toolchain in
  this release. Audit compiler guards, assembly calling conventions, interrupt
  declarations, memory/address types, and RAM-function support. Keep the UART
  rounding correction distinct from compiler compatibility changes.
- Licensing: The archive contains ST's license PDF and source notices, but its
  full terms remain a prerequisite review before vendor integration.
- Verification: Compilation does not prove peripheral operation. Existing
  hardware evidence predates this migration and cannot validate the new image;
  unexecuted target checks must remain explicitly NOT RUN.

## Definition of done
- [ ] Requirement deltas reviewed
- [ ] Design reviewed
- [ ] Test plan reviewed
- [ ] Vendor provenance, license review, and applicable-driver inventory recorded
- [ ] Implementation complete, including SDCC adaptations and UART migration
- [ ] Every applicable driver compile-checked with SDCC
- [ ] Preserved baud divisor and rounding behavior verified
- [ ] Unit tests executed
- [ ] Applicable integration tests executed, including build isolation
- [ ] Firmware resource usage reviewed against target memory limits
- [ ] Applicable target validation tests executed on the migrated firmware
- [ ] Traceability and evidence updated, with remaining verification gaps explicit