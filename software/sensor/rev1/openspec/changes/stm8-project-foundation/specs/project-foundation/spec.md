# Requirement Changes: stm8-project-foundation

## ADDED Requirements

### Requirement: SWR-011 - Target UART smoke handler
The firmware SHALL handle SVT-001 requests over USART1 using internal HSI, PC5 TX, PC6 RX and 115200 baud, 8-N-1 without flow control.

- **Verification:** UT, IT, ANA, SVT
- **Acceptance criteria:** Bounded portable command parsing and target-local polling UART initialization are provided; only complete valid requests run the smoke check and emit a result. Host tests and compile/map analysis do not establish physical UART operation.
- **Traceability:** UT-004, IT-010, IT-001, ANA-001, SVT-001

#### Scenario: Execute a smoke request
- **WHEN** the target receives `RUN:SVT-001` terminated by LF or CRLF
- **THEN** it checks counter initialization, advance, saturation and reset and emits `TEST:SVT-001:PASS` with LF only if the check succeeds, otherwise `TEST:SVT-001:FAIL:counter` with LF.

#### Scenario: Reject damaged input
- **WHEN** input is partial, malformed, overlong, for another ID or affected by a UART receive error
- **THEN** it cannot emit PASS, memory remains bounded and parsing recovers after a newline.

#### Scenario: Keep target operations explicit
- **WHEN** firmware is built or host tests run
- **THEN** no flash, reset or physical serial access occurs; SVT-001 remains NOT RUN until separately authorized and executed on hardware.

### Requirement: SWR-001 - Source and test ownership
The project SHALL provide distinct documented locations for portable application sources, hardware interfaces, STM8-specific sources, unit tests, integration tests, and target validation tests.

- **Verification:** INS
- **Acceptance criteria:** Each category has a tracked directory containing meaningful source or documentation; shared test helpers and generated outputs have separate locations; the README explains ownership and dependency direction.
- **Traceability:** INS-001

#### Scenario: Locate code and tests
- **WHEN** a developer follows the repository layout documentation
- **THEN** each category has an unambiguous location and generated output is excluded from source control.

### Requirement: SWR-002 - Firmware build
The project SHALL build a firmware image for STM8L051F3P6 using the documented target build command.

- **Verification:** IT, ANA
- **Acceptance criteria:** From a clean configured environment, the target build exits zero and produces a nonempty Intel HEX image and linker resource evidence; code/data allocations fit documented device regions and exclude host test dependencies.
- **Traceability:** IT-001, ANA-001

#### Scenario: Build minimal firmware
- **WHEN** the developer runs the target configure and build commands
- **THEN** the firmware image and linker evidence are produced without needing attached hardware.

### Requirement: SWR-003 - Build isolation
The project SHALL keep native test build artifacts and compiler configuration independent from target build artifacts and compiler configuration.

- **Verification:** IT
- **Acceptance criteria:** Native tests configure, compile, and run without invoking SDCC; native and target builds can run in either order without deleting or overwriting each other's caches or outputs; the native build does not compile STM8 register or interrupt code.
- **Traceability:** IT-002

#### Scenario: Switch between build environments
- **WHEN** a developer builds firmware, then native tests, then firmware again
- **THEN** each build retains its own compiler and output directory without cache cleanup.

### Requirement: SWR-004 - Unit test execution
The project SHALL provide a hardware-independent host unit-test command that reports assertion failures as an unsuccessful process result.

- **Verification:** UT, IT
- **Acceptance criteria:** The suite executes at least one real portable application module on x64, covers its nominal, boundary, error, and relevant state transitions, and is repeatable without STM8 or serial hardware. A controlled failing assertion produces a nonzero command exit status.
- **Traceability:** UT-001, IT-003

#### Scenario: Run unit tests without hardware
- **WHEN** the unit-test command is run with all target equipment disconnected
- **THEN** the selected tests execute, report their results, and return zero only if all selected tests pass.

### Requirement: SWR-005 - Integration test execution
The project SHALL provide an independently selectable host integration-test suite that exercises interactions across production module boundaries.

- **Verification:** IT
- **Acceptance criteria:** Host integration selection exercises C module interactions and runner component interactions; excludes other suites and physical hardware; returns nonzero on failure.
- **Traceability:** IT-004, IT-005

#### Scenario: Select integration tests
- **WHEN** the developer selects the host integration suite
- **THEN** at least one test combines portable application code with a hardware-interface fake and at least one combines runner parsing, transport, and reporting using simulated transport.
- **AND** unit and target validation tests are excluded, no physical hardware is contacted or flashed, and a failed integration test produces a nonzero command exit status.

### Requirement: SWR-006 - Validation response evaluation
The validation runner SHALL determine the requested target test outcome from a matching structured response for the current attempt.

- **Verification:** UT, IT, SVT
- **Acceptance criteria:** Matching current-attempt responses yield PASS/FAIL; stale, incomplete, malformed, debug, and wrong-ID input cannot yield PASS.
- **Traceability:** UT-002, IT-005, SVT-001

#### Scenario: Ignore unrelated output
- **WHEN** debug output and a response for another test precede the matching response
- **THEN** only the matching valid response determines the requested test outcome.

#### Scenario: Evaluate a fresh request
- **WHEN** the runner requests `SVT-001`
- **THEN** it clears pre-request buffered input before sending its single outstanding request.
- **AND** `TEST:SVT-001:PASS` yields PASS, while `TEST:SVT-001:FAIL:<reason>` yields FAIL; stale, malformed, or partial input never yields PASS.

### Requirement: SWR-007 - Bounded validation attempt
The validation runner SHALL terminate a started test attempt within its configured overall deadline plus one second of host scheduling tolerance.

- **Verification:** UT, IT
- **Acceptance criteria:** The default deadline is 5 seconds; input cannot extend it; timeout or post-start transport loss yields nonzero FAIL; receive buffering is bounded.
- **Traceability:** UT-003, IT-006

#### Scenario: Target does not complete
- **WHEN** a started target attempt supplies no matching complete response before the deadline
- **THEN** the runner terminates with FAIL, records a timeout reason, and returns a nonzero result.

#### Scenario: Invalid timeout or unbounded input
- **WHEN** a timeout is configured or a started attempt receives silence, partial lines, or continuous unrelated input
- **THEN** only a positive finite timeout is accepted, input never resets the deadline, and buffering remains bounded even without a newline.
- **AND** post-start transport loss terminates with FAIL and nonzero exit status.

### Requirement: SWR-008 - Unavailable target prerequisites
The validation workflow SHALL report an unstarted target test as NOT RUN when required hardware, configuration, or compatible test firmware is unavailable.

- **Verification:** IT, INS
- **Acceptance criteria:** Missing prerequisites produce nonzero NOT RUN with a reason, never PASS or automatic flashing; failure after starting remains FAIL.
- **Traceability:** IT-007, INS-002

#### Scenario: No target equipment
- **WHEN** validation is requested without a usable configured serial device
- **THEN** the workflow records NOT RUN and its missing prerequisite without blocking host tests.
- **AND** missing serial configuration or inability to open the device returns nonzero without flashing.

#### Scenario: Missing firmware versus a started failure
- **WHEN** compatible test firmware is unavailable before invocation
- **THEN** the procedure records NOT RUN, never PASS.
- **AND** a timeout after a request was sent is instead classified FAIL.

### Requirement: SWR-009 - Verification evidence
The project SHALL provide traceable evidence identifying the outcome of each planned verification case.

- **Verification:** INS, IT, SVT
- **Acceptance criteria:** Every SWR has an ownership/test mapping; results carry execution metadata and logs; missing evidence and unexecuted checks are explicit; evidence errors cannot yield success.
- **Traceability:** INS-003, IT-008, SVT-001

#### Scenario: Review incomplete verification
- **WHEN** host suites pass but no compatible target firmware is available
- **THEN** evidence shows the host results and target NOT RUN separately, preserving the outstanding target verification gap.

#### Scenario: Record and inspect evidence
- **WHEN** a verification case is executed
- **THEN** its evidence records verification ID, SWR IDs, command/configuration, environment, outcome, and log location, linked through a checked-in mapping to module/design ownership.
- **AND** target attempts record firmware identity, serial settings, a timestamped transcript, and any FAIL or NOT RUN reason; unavailable preflight fields are explicitly unknown.
- **AND** an evidence output failure prevents a successful runner exit.

### Requirement: SWR-010 - Repeatable entry points
The project SHALL provide documented development commands and matching editor tasks for firmware build, host unit tests, host integration tests, and explicit target validation.

- **Verification:** IT, INS
- **Acceptance criteria:** Fresh setup is documented; dependencies are pinned; post-setup builds/tests work offline; CLI/editor selections agree; Flash remains opt-in.
- **Traceability:** IT-009, INS-004

#### Scenario: Follow documented setup
- **WHEN** a developer follows the setup and workflow documentation in a fresh container
- **THEN** firmware and host suites can be built and run, while explicit target operations document their additional prerequisites.
- **AND** no undocumented files are needed, dependencies are version-pinned, and normal builds/host tests fetch nothing after setup.

#### Scenario: Use editor entry points
- **WHEN** a developer selects an editor build or test task
- **THEN** it selects the same outputs and suites as its documented command.
- **AND** the existing Flash task references a real helper and the new image path, remains explicitly opt-in, and is never a dependency of any test command.