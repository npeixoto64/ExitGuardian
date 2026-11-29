# Tasks: stm8-project-foundation

Task status is recorded below. Creating this checklist is not execution evidence. Complete one logical task at a time; build and run the affected host slice after meaningful changes. Every completed verification task must link its actual command, outcome, and evidence. Keep unavailable hardware execution tasks unchecked and record NOT RUN with a reason.

## Requirements and design
- [x] 1.1 Review the proposed source ownership, compiler separation, and three test layers; confirm active requirement IDs remain unique before implementation. Confirm the foundation excludes UART firmware and the unrelated sandbox Dockerfile request. (SWR: SWR-001, SWR-002, SWR-003, SWR-004, SWR-005, SWR-006, SWR-007, SWR-008, SWR-009; Tests: INS-001, INS-002, INS-003, INS-004)
- [x] 1.2 Verify STM8L051F3P6 code/data regions and stack constraints from vendor documentation and installed SDCC linker support; record device/tool versions and choose explicit linker settings. This resolves the specific resource-layout risk, not a general exploration task. (SWR: SWR-002; Tests: IT-001, ANA-001)

## Implementation
- [x] 2.1 Create the documented source/include/test/support/validation locations with meaningful initial content and ignore generated build, evidence, and Python environment files. Add layout/dependency-direction documentation. (SWR: SWR-001; Tests: INS-001)
- [x] 2.2 Implement the bounded portable counter, small controller, plain C output interface, minimal STM8 adapter, and firmware entry point without peripheral assumptions or dynamic allocation. (SWR: SWR-002, SWR-004, SWR-005; Tests: UT-001, IT-001, IT-004)
- [x] 2.3 Add the root CMake project, independent firmware/host presets, and SDCC toolchain. Produce firmware.ihx and linker reports; exclude all host dependencies from firmware and all device sources from the host build. Run the initial target build check immediately. (SWR: SWR-002, SWR-003; Tests: IT-001, IT-002, ANA-001)
- [x] 2.4 Vendor a released Unity version with upstream license and exact provenance; register native C/Python tests with CTest suite labels and stable IDs. Pin pyserial and document virtual-environment setup; add python3-venv to the container dependency list if required for that setup, without installing unrelated sandbox utilities. (SWR: SWR-004, SWR-005; Tests: IT-003, IT-004, INS-004)
- [x] 2.5 Implement the validation parser and runner with injected transport/clock, case registry, explicit serial settings, preflight NOT RUN, single request, deadline-bound I/O, bounded input/transcripts, and documented exit statuses. No hardware driver or automatic flashing is introduced. (SWR: SWR-006, SWR-007, SWR-008; Tests: UT-002, UT-003, IT-005, IT-006, IT-007)
- [x] 2.6 Implement timestamped UART transcripts and structured summaries, with real/simulated distinction, requirement links, environment/configuration, outcome/reason, and nonzero error on evidence failure. (SWR: SWR-009; Tests: IT-008, INS-003)
- [x] 2.7 Document all commands and setup steps; update VS Code Configure/Build and add separate host unit/integration and opt-in validation tasks. Supply the existing Flash task's missing helper, verify the MCU selector, and update its firmware path without making flashing a test dependency. (Retained tooling work; supplementary inspection: INS-004)

## Unit tests
- [x] 3.1 Implement Unity coverage of nominal initialization/advance, bounds 1/255, saturation without wrap, reset transitions, and rejected zero-bound initialization preserving state. Use the actual portable module source. (SWR: SWR-004; Tests: UT-001)
- [x] 3.2 Implement Python unit tests for matching/incorrect IDs, PASS/FAIL parsing, fragmented/CRLF/malformed/oversized records, fake-clock deadline boundaries, invalid timeouts, write deadlines, and bounded buffering/transcripts. (SWR: SWR-006, SWR-007; Tests: UT-002, UT-003)
- [x] 3.3 Build and execute the unit suite without target equipment, repeat the portable tests for deterministic outcomes, and record commands, versions, exits, and logs. (SWR: SWR-004, SWR-006, SWR-007, SWR-009; Tests: UT-001, UT-002, UT-003)

## Integration tests
- [x] 4.1 Add and execute controller/counter/platform-fake interaction tests and suite-selection checks. Add controlled failure fixtures in disposable nested test setups to prove unit/integration failure propagation and reject empty selections without leaving default tests failing. (SWR: SWR-004, SWR-005; Tests: IT-003, IT-004)
- [x] 4.2 Add and execute simulated runner/transport/evidence tests for stale input clearing, fresh PASS/FAIL, wrong IDs, real-clock short deadline, silence, continuous input, transport loss, missing prerequisites, and failed evidence writes. Record these only as host IT evidence. (SWR: SWR-005, SWR-006, SWR-007, SWR-008, SWR-009; Tests: IT-005, IT-006, IT-007, IT-008)
- [x] 4.3 Execute cross-build/native-build ordering checks, inspect separate caches and outputs, and prove native configuration/build does not invoke SDCC using a sentinel in an isolated environment. Record firmware image validity checks and build evidence. (SWR: SWR-002, SWR-003; Tests: IT-001, IT-002)

## Target validation
- [x] 5.1 Add the target procedure and SVT-001 case definition: explicit compatible-image requirement, verified UART wiring/baud/voltage, container serial access, reset/quiescence, request/response format, deadline, and evidence paths. State that the foundation firmware does not implement the UART contract. (SWR: SWR-006, SWR-008, SWR-009; Tests: INS-002, SVT-001)
- [x] 5.2 Build the final foundation firmware and analyze its link map against device regions, static RAM and stack allowance; record unmeasured runtime stack/timing/power limitations. Do not equate this with target validation. (SWR: SWR-002; Tests: IT-001, ANA-001)
- [x] 5.3 Check actual target prerequisites and record availability, image identity, port access, and any NOT RUN reasons. Passing this prerequisite review does not mark SVT execution complete. (SWR: SWR-008; Tests: INS-002, SVT-001)
- [x] 5.4 Only when compatible test firmware and equipment are supplied, explicitly flash the identified image through ST-Link V2 if needed, execute SVT-001, and preserve UART transcript/report and image/flash evidence. Otherwise leave this task unchecked and record SVT-001 NOT RUN. Do not implement board UART support as a workaround within this scope. (SWR: SWR-006, SWR-009; Tests: SVT-001)

## Regression and completion
- [x] 6.1 Re-run the complete host unit and integration suites and target compile check after final workflow changes. No pre-existing requirements/tests were found; the new suites form the regression baseline. Re-run real SVT only when its prerequisites are available. (SWR: SWR-002, SWR-003, SWR-004, SWR-005, SWR-006, SWR-007, SWR-008, SWR-009; Tests: UT-001, UT-002, UT-003, IT-001, IT-002, IT-003, IT-004, IT-005, IT-006, IT-007, IT-008, SVT-001)
- [x] 6.2 Complete the layout, prerequisite, task/dependency, and traceability inspections using implemented files and actual evidence; update tests/traceability.md and the verification summary. (SWR: SWR-001, SWR-008, SWR-009; Tests: INS-001, INS-002, INS-003, INS-004)
- [x] 6.3 Review implementation against active acceptance criteria, preserve failed/unexecuted cases and deviations, and document remaining resource and hardware gaps. Do not call all requirements verified while required evidence is missing. (SWR: SWR-001, SWR-002, SWR-003, SWR-004, SWR-005, SWR-006, SWR-007, SWR-008, SWR-009; Tests: INS-003, ANA-001, SVT-001)

## Approved UART extension
- [x] 7.1 Implement bounded portable SVT-001 parsing and counter smoke check with host tests for valid, fragmented, malformed, oversized and error-recovery input. (SWR: SWR-011; Tests: UT-004)
- [x] 7.2 Verify vendor register definitions; add HSI/USART1 polling driver for PC5 TX and PC6 RX at 115200 8-N-1, compose in main and test through a UART fake. Build and analyze the updated image. (SWR: SWR-002, SWR-003, SWR-011; Tests: IT-010, IT-001, ANA-001)
- [x] 7.3 Update current UART instructions, case registry, traceability and resource evidence; run complete host regression and build-isolation checks. Keep real SVT and flashing separate. (SWR: SWR-006, SWR-009, SWR-011; Tests: UT-004, IT-010, IT-002, INS-002, INS-003, SVT-001)

## Task 4.4 removal - 2026-11-29

The user requested and confirmed removal of task 4.4 from this checklist,
then withdrew SWR-010 and IT-009, including the dependency-pin regression.
Both IDs are reserved and must not be reused. They are no longer active
acceptance gates. Existing tooling and supplementary INS-004 are retained.
No fresh setup, offline repetition or editor-task verification was performed.
The prerequisite check is retained in
[verification.md](../../../tests/verification.md#task-44-prerequisite-recheck---2026-11-29).
Current progress is 25/25 tracked tasks complete. This reflects task removal,
not successful verification of the withdrawn requirement or case. Historical
task counts and incomplete-task statements below predate this removal.

## Task 5.4 completion - 2026-11-29

Reviewed the retained real-target run from 2026-11-27:
`build/evidence/svt-001-20261127T145309Z-82ef4ca7-retry/summary.json` and
`uart.jsonl` record PASS, exit 0, one request and the matching response in
0.018899650 seconds. The adjacent `svt-001-20261127T145309Z-82ef4ca7-flash.log`
records 692 bytes programmed with ST-Link; its `-firmware.sha256` file matches
the run, current image and independent build summary. Exact command, hardware
configuration, evidence links, prior failures and limitations are recorded in
[verification.md](../../../tests/verification.md#task-54-evidence-review---2026-11-29).
A Node assertion check of the JSON, decoded transcript, timing, hashes and
flash/build records passed (exit 0). No new hardware operation was performed.
Progress at task 5.4 closure was 25/26, before task 4.4 was removed above.

## Historical UART extension execution notes - 2026-11-23

The user approved this scope extension after supplying PC5/PC6, internal HSI
and 115200 baud. Original task wording and execution notes below describe the
pre-UART baseline; their no-UART restrictions are superseded by section 7.
Task 5.4 remains unchecked and does not authorize flashing in this turn.
Task 7.1 evidence: native configure/build and UT-004 passed; three Unity cases
are retained in build/host/uart-unit.log. An initial test expected a 10-byte
command; correcting its assertion to the actual 11-byte length resolved it.
Task 7.2 evidence: UT-004 and IT-010 pass (build/host/uart-service.log), SDCC
configure/build and tools/check_firmware.py pass. The image uses 672 Flash and
6 static RAM bytes. Register/assembly review is in src/platform/stm8/README.md;
updated allocation/call-chain review is in cmake/target-memory.md. No hardware
operation occurred; register side effects and physical baud remain unverified.
Task 7.3 evidence: all 12 host CTest entries passed in build/host/uart-regression.log;
tools/check_builds.py passed with new evidence in build/evidence/uart-build-isolation/.
The current/independent image hashes match. Registry/procedure/resource docs and
11-SWR/20-case traceability are updated; strict OpenSpec validation passed.
Current status is 24/26 complete. No flash/reset/serial operation was performed;
tasks 4.4 and 5.4 remain incomplete. See the current section of tests/verification.md.

## Historical execution notes - 2026-11-23
- Task 1.1 completed: read all five planning artifacts; searched requirement headings across `openspec/**/*.md` and found exactly ten definitions, SWR-001 through SWR-010, all in this change's spec. Confirmed portable/target ownership, separate compiler caches, host UT/IT versus real-target SVT, and exclusions. This planning review does not complete INS-001 through INS-004, which require implemented files.
- Task 1.2 BLOCKED: `sdcc --version` reports 4.2.0 #13081; `sdcc -mstm8 --help` exposes code/data/stack location options. ST's product page confirms 8 KiB Flash and 1 KiB RAM: https://www.st.com/en/microcontrollers-microprocessors/stm8l051f3.html. Exact device address regions and stack constraints have not yet been verified from the vendor datasheet.
- Documentation retrieval: web extraction of https://www.st.com/resource/en/datasheet/stm8l051f3.pdf failed; direct curl returned HTTP/2 error 92; retry with `--http1.1 --max-time 40` timed out with exit 28 and zero bytes. The local sdcc-doc directory has no manual PDF despite package metadata listing one. A temporary pypdf 6.1.3 reader was installed under the tool's TMPDIR only; no project dependency or Dockerfile was changed.
- Original pause: no firmware source/build files had been created and all planned verification cases were NOT RUN.
- Task 1.2 resumed and completed using the user-supplied `datasheets/stm8l051f3.pdf`: DS9178 Rev 4, page 26 Figure 4 and page 38 Table 8 confirm Flash 0x8000-0x9FFF, RAM 0x0000-0x03FF, and reset SP 0x03FF. Selected settings, tool versions, and the 256-byte project stack budget are recorded in `cmake/target-memory.md`. Actual image/map analysis remains pending.
- Task 4.4 NOT RUN: no docker, podman or devcontainer executable and no Docker socket are available. Fresh/offline container evidence cannot be substituted with this existing container. Editor Build and Unit Tests invocations returned no retrievable terminal, so editor execution is unverified. Keep this task unchecked as specified; continue independent documented checks.
- Task 5.1 completed: `tests/validation/README.md` and `cases.json` define the procedure and SVT-001. No compatible UART image is included and no flash or target validation was executed. Current execution evidence is maintained in `tests/verification.md`.
- Final review: 21/23 tasks complete. Task 4.4 (fresh environment/editor execution) and task 5.4 (real SVT) remain unchecked with NOT RUN evidence. All 10 native CTest entries and final firmware compile/map checks passed. `tests/traceability.md` maps all ten SWRs and all 18 cases. SWR-006/SWR-009 target evidence and SWR-010 fresh-environment evidence remain incomplete; no archive or full-verification claim is made.