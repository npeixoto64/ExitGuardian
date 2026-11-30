# stm8l-peripheral-drivers Specification

## Purpose
TBD - Created by archiving change integrate-stm8l-peripheral-drivers. Update Purpose after archive.

## Requirements

### Requirement: SWR-012 - Vendor driver provenance
The project SHALL identify the ST release and local modifications used by its peripheral-driver dependency.

- **Verification:** INS
- **Acceptance criteria:** Reproducible source identity and completed license review as specified below.
- **Traceability:** INS-005.

#### Scenario: Identify the baseline
- **WHEN** the vendor dependency is integrated
- **THEN** it records STSW-STM8016 V1.6.2, driver V1.6.1, archive SHA256, original file identities, and reproducible patches.
- **AND** the MCD-ST Liberty SW License Agreement V2 and notices are retained, with applicable use, modification, and redistribution conditions reviewed and recorded.

#### Scenario: Reproduce locally adapted drivers
- **WHEN** a developer checks the supplied archive against the recorded checksum and applies the recorded adaptations
- **THEN** the resulting driver sources match the dependency, with compiler adaptations distinguishable from the baud-rounding correction.

#### Scenario: License review is unresolved
- **WHEN** the included license has not been reviewed or a necessary permission remains unresolved
- **THEN** vendor integration remains blocked and no completed licensing review is claimed.

### Requirement: SWR-013 - Device-applicable driver availability
The target build SHALL provide SDCC-compiled implementations of every ST peripheral-driver module applicable to STM8L051F3P6.

- **Verification:** INS, IT, ANA
- **Acceptance criteria:** Complete device inventory and successful compile/link checks below.
- **Traceability:** INS-006, IT-011, ANA-002, IT-001, IT-002, ANA-001.

#### Scenario: Determine applicability
- **WHEN** the driver inventory is reviewed
- **THEN** it accounts for every source module against DS9178/RM0031 and ST guards, selecting STM8L05X_LD_VL and documenting exclusions.

#### Scenario: Compile unused applicable drivers
- **WHEN** the firmware is built while the application uses only the UART-related subset
- **THEN** every applicable driver is compiled, while production linking selects the referenced archive members and their dependencies.
- **AND** every applicable public function has a compiled definition, compiler-specific entry points pass target-only link checks, and existing memory and host-isolation requirements remain satisfied.

#### Scenario: Detect an incomplete port
- **WHEN** an applicable module or public function is missing, stubbed, or fails its compile/link check
- **THEN** driver-completeness verification fails even if the UART firmware image builds successfully.

### Requirement: SWR-014 - Vendor-backed UART adapter
The firmware SHALL implement the existing platform_uart_* interface through ST's peripheral drivers.

- **Verification:** INS, IT, SVT
- **Acceptance criteria:** Vendor-backed operations and a passing migrated-image SVT-001 as specified below.
- **Traceability:** INS-007, IT-010, SVT-001.

#### Scenario: Inspect the migrated adapter
- **WHEN** the adapter is inspected
- **THEN** USART transfers/configuration, clock setup, GPIO configuration, and pin remapping use vendor APIs without a duplicate numeric register map or changes to public interfaces and the portable protocol.

#### Scenario: Run the migrated smoke handler
- **WHEN** a separately authorized target run sends RUN:SVT-001 followed by LF or CRLF to the migrated image
- **THEN** the existing handler returns its matching structured PASS or FAIL response through the vendor-backed UART adapter, with the same protocol semantics as before migration.
- **AND** SVT-001 passes on the migrated image with HSI, PC5 TX, PC6 RX, 115200 baud, 8-N-1 and no flow control; host-only results cannot substitute for this physical test.

### Requirement: SWR-015 - Preserved UART baud accuracy
The UART initialization SHALL use the nearest representable baud divisor for a valid supported clock and requested baud rate, rounding exact half-divisor ties upward.

- **Verification:** UT, ANA
- **Acceptance criteria:** Divisor 139 at 16 MHz / 115200 baud; overflow-free rounding within the documented valid range.
- **Traceability:** UT-005, ANA-003.

#### Scenario: Preserve the current serial configuration
- **WHEN** the migrated firmware configures USART1 for 115200 baud from nominal 16 MHz HSI
- **THEN** its divisor is 139 rather than ST's original truncated divisor 138.
- **AND** it writes BRR2=0x0B before BRR1=0x08; nominal divider-only error is approximately -0.07994%, excluding oscillator tolerance.

#### Scenario: Exercise arithmetic boundaries
- **WHEN** valid input cases cover exact division, rounding down, rounding up, and minimum/maximum representable divisors
- **THEN** each result equals the mathematical nearest integer without intermediate overflow.

#### Scenario: Round a halfway result
- **WHEN** a valid clock and baud pair has an ideal divisor exactly halfway between two representable integers
- **THEN** initialization selects the higher integer without arithmetic overflow.

### Requirement: SWR-016 - Preserved UART failure behavior
The migrated UART adapter SHALL preserve the existing bounded polling and error-reporting contract.

- **Verification:** INS, ANA, UT, IT
- **Acceptance criteria:** At most 65535 readiness checks per wait; preserved initialization, RX, TX, and failure behavior below.
- **Traceability:** INS-007, ANA-003, UT-004, IT-010.

#### Scenario: Peripheral readiness never arrives
- **WHEN** HSI readiness, transmit-buffer availability, or transmit completion never becomes set
- **THEN** the corresponding call returns failure within its polling-count bound rather than waiting indefinitely.
- **AND** existing fail-stop behavior remains unchanged; polling-count bounds are not wall-clock deadlines.

#### Scenario: Reject an incompatible clock configuration
- **WHEN** the selected clock is not HSI or LSE owns PC5/PC6
- **THEN** initialization fails without switching the source or disturbing LSE; successful HSI initialization preserves factory trim.

#### Scenario: Poll without a received byte
- **WHEN** RXNE is clear
- **THEN** receive returns UART_IDLE without consuming data or blocking.

#### Scenario: Receive a damaged byte
- **WHEN** RXNE is set and the sampled receive status contains an overrun, noise, framing, or parity error
- **THEN** the adapter consumes the received byte and reports UART_ERROR so the portable parser invalidates the line through its next newline.
- **AND** receive status is sampled before consuming data; a received byte without those errors yields UART_BYTE.

#### Scenario: Complete transmission
- **WHEN** a string, including an empty string, is transmitted
- **THEN** writes wait for TXE and success is returned only after TC is observed following the final byte, with no data writes for an empty string.

### Requirement: SWR-017 - RAM execution support
The SDCC driver integration SHALL provide a documented execution path in RAM for applicable vendor routines that require RAM execution.

- **Verification:** IT, ANA
- **Acceptance criteria:** Successful target-only harness linking and complete RAM-path analysis below.
- **Traceability:** IT-012, ANA-002.

#### Scenario: Link RAM-dependent operations
- **WHEN** the target-only harness links the applicable Flash operations using the documented initialization path
- **THEN** the map and generated-code analysis demonstrate a complete RAM-resident execution path and bounded allocation on STM8L051F3P6.
- **AND** load image, runtime addresses, copy extent, relocations, and dependencies are accounted for, with no unavailable Flash fetches or reserved-stack overlap.
- **AND** vendor signatures remain available and initialization/interrupt-safety preconditions are documented; static evidence is distinguished from physical execution.

#### Scenario: Incomplete RAM placement
- **WHEN** a RAM-dependent operation can fetch unavailable Flash code or constants, or its allocation overlaps the reserved stack
- **THEN** RAM-execution verification fails and full driver support cannot be marked complete.