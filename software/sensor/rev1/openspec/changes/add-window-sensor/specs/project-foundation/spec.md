# Requirement Changes: Validation Profile Scope

## MODIFIED Requirements

### Requirement: SWR-011 - Target UART smoke handler
The Debug (validation) firmware SHALL handle SVT-001 requests over USART1 using internal
HSI, PC5 TX, PC6 RX and 115200 baud, 8-N-1 without flow control.

- **Verification:** UT, IT, ANA, SVT
- **Acceptance criteria:** Preserve bounded parsing and the smoke responses
  below in validation only; physical operation requires target execution.
- **Traceability:** UT-004, IT-010, IT-001, ANA-001, SVT-001, IT-015.

#### Scenario: Execute a smoke request
- **WHEN** the validation target receives RUN:SVT-001 terminated by LF or CRLF
- **THEN** it checks counter initialization, advance, saturation and reset and
  emits TEST:SVT-001:PASS with LF only if the check succeeds, otherwise
  TEST:SVT-001:FAIL:counter with LF.

#### Scenario: Reject damaged input
- **WHEN** input is partial, malformed, overlong, for another ID or affected
  by a UART receive error
- **THEN** it cannot emit PASS, memory remains bounded and parsing recovers
  after a newline.

#### Scenario: Keep target operations explicit
- **WHEN** firmware is built or host tests run
- **THEN** no flash, reset or physical serial access occurs; SVT-001 remains
  NOT RUN until separately authorized and executed on a validation image.

#### Scenario: Select production for a UART test
- **WHEN** preflight identifies the installed image as Release (production)
- **THEN** the runner reports NOT RUN for incompatible firmware without sending
  a request, flashing another image, or treating production silence as a smoke failure.
