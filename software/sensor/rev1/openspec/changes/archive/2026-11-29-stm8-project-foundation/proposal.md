# Change Proposal: stm8-project-foundation

## Problem / Motivation
The workspace has a development container, VS Code tasks, and OpenSpec configuration, but no software sources, CMake project, or tests. Existing editor tasks reference a missing toolchain file and flash script. Developers need a buildable starting point with distinct unit, integration, and target validation workflows.

Inspection confirmed CMake, Ninja, SDCC, GCC, CTest, and stm8flash are available in the current container. There are no existing capability specifications or active changes to migrate.

## Scope
### Approved removal - 2026-11-29
The user withdrew SWR-010 and IT-009, including the dependency-pin regression,
from active scope. Their IDs are retired and must not be reused. Fresh-container
and offline/editor workflow verification is no longer an acceptance gate for
this change; its earlier NOT RUN evidence is retained as history, not PASS.
Existing documentation, pinned dependencies, build commands and editor tasks
remain implemented. INS-004 is retained as supplementary inspection evidence.

### Approved extension - 2026-11-23
The user approved the target UART driver and SVT-001 handler with PC5 TX, PC6
RX, internal HSI and 115200 baud. This supersedes the original UART exclusions
below. Use polling, 8-N-1, no flow control and host-testable command handling.
Flashing still requires a separate explicit request. Historical results apply
to their recorded image; rebuild and recheck resources for this extension.

### In scope
- Separate portable C application logic, hardware interfaces, and STM8-specific implementation.
- Provide isolated CMake builds for STM8L051F3P6 firmware and native x64 tests.
- Include one small portable example compiled into firmware and exercised by Unity unit tests and host integration tests.
- Provide separate unit, integration, and validation test directories, shared fixtures/fakes, and generated evidence locations.
- Add a Python UART validation runner with explicit configuration, bounded execution, structured results, and host tests of the runner.
- Provide the approved polling UART driver and SVT-001 handler, with the documented target procedure. Hardware execution remains conditional on verified equipment and flashed image identity.
- Provide reproducible dependency setup, build/test commands, and matching VS Code tasks. Keep the existing Flash entry point coherent with the new firmware output; flashing remains explicit and separate from tests.
- Record requirement-to-test traceability and distinguish PASS, FAIL, and NOT RUN.

### Out of scope
- Product application features, an RTOS, peripheral libraries, or generalized hardware abstraction frameworks.
- Additional board peripherals, UART interrupts/DMA, and any claim of physical UART validation without real-target evidence.
- Automatic flashing, hardware provisioning, hardware emulation, CI service setup, and performance or low-power certification.
- Installing editor sandbox utilities (bubblewrap/socat); these are unrelated to the source/test foundation and the earlier Dockerfile request remains unresolved.
- Implementation during this proposal workflow.

## Affected requirements
| Requirement ID | Summary | Change type |
|---|---|---|
| SWR-001 | Distinct source and test ownership locations | New |
| SWR-002 | Build a target firmware image | New |
| SWR-003 | Isolate native and target builds | New |
| SWR-004 | Execute hardware-independent unit tests | New |
| SWR-005 | Execute host integration tests separately | New |
| SWR-006 | Evaluate target validation responses | New |
| SWR-007 | Bound target validation execution | New |
| SWR-008 | Report unavailable target prerequisites | New |
| SWR-009 | Preserve test traceability and evidence | New |
| SWR-011 | Provide HSI/PC5/PC6 UART smoke handler | Approved extension |

## Risks and constraints
- Hardware: the user confirmed PC5 TX, PC6 RX, internal HSI and 115200 baud. ST-Link V2 and FT232 were detected on USB, but serial-node mapping, electrical compatibility and flashed image identity still need verification. Target validation remains NOT RUN until explicitly executed. A host simulation cannot establish an SVT pass.
- Timing: Host tests do not establish MCU timing. UART attempts use an overall monotonic deadline, including when unsolicited input continues arriving.
- RAM/Flash: The STM8L051F3P6 has tight resource limits. Check exact device limits against vendor documentation and inspect linker output; Unity, Python, and fakes must never enter the firmware image.
- Power: No new low-power behavior or power acceptance claim is introduced.
- Compatibility: SDCC and GCC differ in integer widths and extensions. Use explicit-width types where needed and isolate registers, compiler attributes, and interrupt declarations from portable code. CMake caches must not be shared across compilers.
- Dependencies: Pin Unity and Python serial dependencies; keep host tests independent of serial hardware and avoid downloads during normal builds/tests after setup.
- Existing workflows: Update all editor output paths together. stm8flash is already installed by the container; its device selector must be verified before an explicit flash operation.

## Definition of done
- [ ] Requirement deltas reviewed
- [ ] Design reviewed
- [ ] Test plan reviewed
- [ ] Implementation complete
- [ ] Unit tests executed
- [ ] Applicable integration tests executed
- [ ] Applicable target validation tests executed, or explicitly recorded NOT RUN with missing prerequisites and remaining gaps
- [ ] Traceability and evidence updated

## Requirement quality checklist
All requirement deltas are additions; no existing requirements are modified or removed.

- [x] Each requirement states one mandatory behavior with SHALL.
- [x] Measurable acceptance criteria and verification methods are defined.
- [x] Detailed acceptance cases are captured as scenarios.
- [x] IDs are unique and permanent within the currently inspected project.
- [x] Every requirement links to planned verification cases.