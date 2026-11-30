# Requirement Changes: Validation UART Adapter Scope

## MODIFIED Requirements

### Requirement: SWR-014 - Vendor-backed UART adapter
The Debug (validation) firmware SHALL implement the existing platform_uart_* interface
through ST's peripheral drivers.

- **Verification:** INS, IT, SVT
- **Acceptance criteria:** Vendor-backed operations and a passing validation-image
  SVT-001; SWR-015/016 still govern baud and bounds. Production omits this adapter.
  Production denotes Release under SWR-030; UART support is the only
  functional difference between the two builds.
- **Traceability:** INS-007, IT-010, SVT-001, IT-015.

#### Scenario: Inspect the migrated adapter
- **WHEN** the validation adapter is inspected
- **THEN** USART transfers/configuration, clock setup, GPIO configuration and
  pin remapping use vendor APIs without a duplicate numeric register map or
  changes to public interfaces and the portable smoke protocol.

#### Scenario: Run the migrated smoke handler
- **WHEN** a separately authorized target run sends RUN:SVT-001 followed by
  LF or CRLF to the validation image
- **THEN** the existing handler returns its matching structured PASS or FAIL
  response through the vendor-backed UART adapter, with the same protocol
  semantics as before the profile split.
- **AND** SVT-001 passes with HSI, PC5 TX, PC6 RX, 115200 baud, 8-N-1 and
  no flow control; host-only results cannot substitute for this physical test.
