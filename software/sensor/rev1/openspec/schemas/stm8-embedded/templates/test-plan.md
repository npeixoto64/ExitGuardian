# Test Plan: {{change-name}}

## Test environment

### Host unit tests
- OS / toolchain:
- Test framework:
- Build command:
- Execution command:

### Target validation
- Target: STM8L051F3P6
- Programmer/debugger: ST-Link V2
- Serial adapter / UART:
- Serial settings (baud, parity, data bits, stop bits):
- Firmware build / flash procedure:
- Required fixtures or external equipment:

## Test traceability matrix

| Requirement ID | Test ID | Type | Location | Status |
|---|---|---|---|---|
| SWR-XXX | UT-XXX | UT | Host x64 | Planned |
| SWR-XXX | SVT-XXX | SVT | STM8 target | Planned |

## Test cases

### UT-XXX — <test title>
- **Requirement(s):** SWR-XXX
- **Type:** UT
- **Execution:** Host x64
- **Preconditions / setup:**
- **Procedure:**
  1.
- **Expected result:**
- **Pass criteria:**
- **Evidence:** Test log / assertion output

### IT-XXX — <test title>
- **Requirement(s):** SWR-XXX
- **Type:** IT
- **Execution:** Host or target (specify)
- **Preconditions / setup:**
- **Procedure:**
  1.
- **Expected result:**
- **Pass criteria:**
- **Evidence:**

### SVT-XXX — <test title>
- **Requirement(s):** SWR-XXX
- **Type:** SVT
- **Execution:** STM8L051F3P6 target
- **Preconditions / setup:**
- **Serial command / stimulus:**
- **Expected UART response:**
- **Timeout:**
- **Procedure:**
  1.
- **Expected result:**
- **Pass criteria:**
- **Evidence:** Captured UART log, test report, and relevant measurement

## Test protocol
Define the machine-readable UART protocol used by the PC test runner. Example:
- `TEST:<test-id>:PASS`
- `TEST:<test-id>:FAIL:<reason>`
- `INFO:<message>`

Document escaping, line endings, startup behavior, and how debug messages are separated from test responses.

## Test execution summary
| Test ID | Result | Date/build | Evidence / notes |
|---|---|---|---|
| | NOT RUN | | |

Use only: PASS, FAIL, NOT RUN, BLOCKED.

## Coverage / gaps
- Requirements verified:
- Requirements failed:
- Requirements not tested:
- Justified INS / ANA verification:
- Remaining risks: