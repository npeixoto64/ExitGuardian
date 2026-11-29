# Test Plan: stm8-project-foundation

## Scope removal - 2026-11-29

The user removed task 4.4, then withdrew SWR-010 and IT-009, including the
dependency-pin regression. Both IDs are reserved and must not be reused.
All 25 remaining tracked tasks are complete. Fresh-environment verification
was not executed or passed; its earlier NOT RUN evidence remains historical,
not an active acceptance gap in this change. Existing build/editor workflows
remain implemented. INS-004 is retained as supplementary inspection evidence.

## Test environment

### Approved UART extension
The user-approved SWR-011 extension supersedes the original externally supplied
image prerequisite: rebuilt firmware supplies the handler for HSI, PC5 TX,
PC6 RX and 115200 8-N-1. Record its checksum before explicit flashing.
SVT-001 now also maps to SWR-011; real-target status remains NOT RUN.

Execution update (2026-11-29): the retained 2026-11-27 real-target PASS closes
task 5.4. The NOT RUN statement above is historical planning context. The
execution summary and coverage below reflect the evidence review in
`tests/verification.md`; no new target run occurred during that review.

### UT-004 - Firmware request parsing and smoke check
- **Requirement(s):** SWR-011
- **Procedure:** Exercise production C with LF/CRLF, fragments, multiple requests,
	wrong IDs, suffixes, embedded NUL/non-ASCII, repeated CR, overlong input and
	receive-error invalidation. Verify no premature output and recovery after LF.
- **Pass criteria:** Only exact complete requests produce a result; the real
	counter smoke check succeeds; parser state stays bounded. Host-only evidence.

### IT-010 - Firmware service with UART fake
- **Requirement(s):** SWR-003, SWR-011
- **Procedure:** Link the real service/parser/counter with a fake UART. Check
	idle polling, valid response, transport errors, TX failure propagation and
	single-request sequencing. No STM8 registers or hardware are accessed.
- **Pass criteria:** Exact response bytes and no unsolicited or damaged-request
	PASS. Compile/map checks and real SVT remain separate evidence.

### Host unit tests
- OS / toolchain: x64 Linux development container, GCC, CMake, Ninja, CTest, Python 3; SDCC for firmware build checks only.
- Test framework: pinned vendored Unity for C; Python `unittest` for validation tools; CTest labels separate unit and integration suites.
- Build command: `cmake --preset host` followed by `cmake --build --preset host`.
- Execution command: `ctest --test-dir build/host -L unit --output-on-failure --no-tests=error`.
- Integration execution: `ctest --test-dir build/host -L integration --output-on-failure --no-tests=error`.
- Hardware: none; all host serial/USB access is replaced by test doubles. Use disposable evidence directories and capture tool versions, source revision (when available), commands, exit codes, and logs.
- These entry points are implemented. Actual execution outcomes and evidence are recorded below and in `tests/verification.md`.

### Target validation
- Target: STM8L051F3P6.
- Programmer/debugger: ST-Link V2; existing container provides stm8flash.
- Serial adapter / UART: operator-supplied voltage-compatible adapter, verified board TX/RX/GND wiring, and serial device accessible inside the container.
- Serial settings: explicit board-configured baud, 8 data bits, no parity, 1 stop bit, no flow control; no guessed baud or pin assignment.
- Firmware build / flash procedure: build the current UART-enabled image with the firmware preset, record its checksum and confirm the HSI/PC5/PC6/115200 configuration. Explicitly flash through ST-Link V2 only when authorized; record image identity and flash output. Older pre-UART images are incompatible. A build does not update the connected board.
- Required fixtures: target power, programmer, serial adapter, known firmware, and exclusive serial access. Verify compatible electrical levels before connecting.
- If any required equipment/configuration/image is unavailable, record SVT-001 as NOT RUN with the reason. No simulated test result closes this gap.

## Test traceability matrix

| Requirement ID | Test ID | Type | Location | Status |
|---|---|---|---|---|
| SWR-001 | INS-001 | INS | Repository | Planned |
| SWR-002 | IT-001, ANA-001 | IT, ANA | Host build/map review | Planned |
| SWR-003 | IT-002 | IT | Host x64 | Planned |
| SWR-004 | UT-001, IT-003 | UT, IT | Host x64 | Planned |
| SWR-005 | IT-004, IT-005 | IT | Host x64 | Planned |
| SWR-006 | UT-002, IT-005, SVT-001 | UT, IT, SVT | Host and real target, separately | Planned |
| SWR-007 | UT-003, IT-006 | UT, IT | Host x64 | Planned |
| SWR-008 | IT-007, INS-002 | IT, INS | Host/procedure review | Planned |
| SWR-009 | IT-008, INS-003, SVT-001 | IT, INS, SVT | Host/review/target | Planned |
| SWR-011 | UT-004, IT-010, IT-001, ANA-001, SVT-001 | UT, IT, ANA, SVT | Host/static and real target, separately | Host/static PASS; SVT PASS on 2026-11-27 |

## Test cases

### UT-001 - Portable example behavior
- **Requirement(s):** SWR-004
- **Type / execution:** UT, host x64.
- **Preconditions / setup:** Unity executable links the real counter source with no device headers or target libraries.
- **Procedure:** Initialize with bounds 1 and 255; advance from zero, at bound minus one, and repeatedly at the bound; reset; attempt invalid initialization with zero bound on an existing valid state. Repeat the test executable twice.
- **Expected result:** Valid initialization starts at zero; increments saturate without wrapping; reset returns zero; invalid initialization returns error without mutating valid state. Both runs have identical outcomes.
- **Pass criteria:** All assertions pass without hardware, external timing, or nondeterministic input.
- **Evidence:** Unity output, command, executable/build identity, and CTest result.

### UT-002 - UART record parsing
- **Requirement(s):** SWR-006
- **Type / execution:** UT, host x64.
- **Preconditions / setup:** Pure parser tests, no serial library or device access.
- **Procedure:** Supply matching PASS and FAIL records, LF and CRLF, fragmented lines, other IDs, debug messages, empty/malformed records, invalid bytes, empty failure reasons, extra PASS suffixes, and oversized lines.
- **Expected result:** Only complete well-formed matching records are accepted. Failure reason is preserved. Unrelated or malformed input never yields PASS; an oversized line is discarded through newline before parsing resumes.
- **Pass criteria:** Every expected parser result is asserted, including correct recovery after an oversized record.
- **Evidence:** Python unit-test output and case names.

### UT-003 - Deadline and bounded buffering
- **Requirement(s):** SWR-007
- **Type / execution:** UT, host x64.
- **Preconditions / setup:** Injected monotonic clock and transport; configurable timeout and evidence sink.
- **Procedure:** Advance fake time during silence, repeated debug messages, and a never-terminated line. Test response immediately before/after deadline, blocked write simulation, zero/negative/nonfinite timeout, 256-byte line limit, and 1 MiB transcript cap.
- **Expected result:** Deadline is never reset by input; expired attempts fail; invalid timeout is rejected before serial activity; buffers and logs stay bounded.
- **Pass criteria:** Exact transition and exit-status assertions succeed without wall-clock sleeps.
- **Evidence:** Python unit-test log with boundary cases.

### IT-001 - Target configure and link
- **Requirement(s):** SWR-002
- **Type / execution:** IT, host running SDCC cross-build.
- **Preconditions / setup:** Implemented firmware preset; fresh disposable firmware build directory; SDCC installed.
- **Procedure:** Run target configure/build; inspect the generated image and linker reports; repeat an incremental build.
- **Expected result:** Both builds exit zero; nonempty `build/firmware/firmware.ihx` has valid Intel HEX records and an EOF record; linker reports are retained.
- **Pass criteria:** Image validity and output existence checks pass; no host test executable or library is linked into firmware.
- **Evidence:** Build log, compiler version, image checksum, map/linker files. This is not a target execution test.

### IT-002 - Compiler and cache isolation
- **Requirement(s):** SWR-003
- **Type / execution:** IT, host x64.
- **Preconditions / setup:** Both presets; disposable test checkout/build outputs; a failing SDCC sentinel in PATH for the host-only check.
- **Procedure:** Configure/build host tests with the SDCC sentinel and confirm it is not invoked. Restore normal tools. Build firmware -> host -> firmware and host -> firmware -> host. Inspect caches and command logs.
- **Expected result:** Each build retains the correct compiler, independent cache and outputs; host builds contain no target platform source.
- **Pass criteria:** All normal builds pass without cache deletion, and the sentinel records zero invocations during host-only work.
- **Evidence:** CMake cache compiler selections, build logs, sentinel record, output paths.

### IT-003 - Unit suite discovery and failure propagation
- **Requirement(s):** SWR-004
- **Type / execution:** IT, host x64.
- **Preconditions / setup:** Native build and separately invoked controlled failing Unity fixture.
- **Procedure:** List selected unit tests, run the normal unit command, then run a disposable nested CTest setup containing the failing fixture; select an absent label with `--no-tests=error`.
- **Expected result:** Normal suite passes with nonzero test count; the failing assertion and empty selection both return nonzero status.
- **Pass criteria:** Parent self-check confirms these exits without leaving a failing test in default discovery.
- **Evidence:** Selection list, normal and controlled-failure logs, all process statuses.

### IT-004 - Application integration and suite selection
- **Requirement(s):** SWR-005
- **Type / execution:** IT, host x64.
- **Preconditions / setup:** Real counter and controller linked with state-recording platform fake.
- **Procedure:** Drive initialization, updates to saturation, invalid initialization, and reset through the controller; inspect fake output values/order. List integration selection and invoke a controlled failing integration fixture in a disposable nested test setup.
- **Expected result:** Published states agree with counter behavior; no rejected operation publishes invalid state; selected suite contains integration tests only; deliberate failure returns nonzero.
- **Pass criteria:** Interaction/order assertions and selection/exit-status checks pass; no serial, USB, or flash operation occurs.
- **Evidence:** CTest selection, Unity assertion log, fake call history, failure-propagation log.

### IT-005 - Validation runner composition
- **Requirement(s):** SWR-005, SWR-006
- **Type / execution:** IT, host x64; simulated transport, not SVT.
- **Preconditions / setup:** Real runner/parser/evidence writer with fake serial transport and disposable output.
- **Procedure:** Queue a stale matching PASS before request, then supply debug/wrong-ID/partial records followed by a fresh matching PASS. Repeat with matching FAIL and reason. Assert reset-input precedes the single transmitted request.
- **Expected result:** Stale input is cleared; only a valid post-request record finishes the attempt; exit statuses are 0 and 1 respectively; simulated mode is recorded.
- **Pass criteria:** Request order, exact outcomes, reason, and evidence all match expectations.
- **Evidence:** Simulated transcripts, JSON summaries, fake transport call log.

### IT-006 - Timeout and transport failure
- **Requirement(s):** SWR-007
- **Type / execution:** IT, host x64.
- **Preconditions / setup:** Fake transport with production monotonic clock for a short wall-clock case; deterministic clock for exhaustive cases.
- **Procedure:** Run 0.1-second attempts with silence and continuous irrelevant input; measure elapsed monotonic time. Simulate write/read errors after attempt start and a transcript-cap breach.
- **Expected result:** Started attempts return FAIL (exit 1) with the appropriate reason; short deadline cases terminate within 1.1 seconds.
- **Pass criteria:** All failure classifications and runtime bounds hold; handles close on every terminal path.
- **Evidence:** Measured elapsed values, runner output, transcripts, summaries, handle-closure assertions.

### IT-007 - Missing prerequisites
- **Requirement(s):** SWR-008
- **Type / execution:** IT, host x64.
- **Preconditions / setup:** Temporary evidence destination; no real target access.
- **Procedure:** Invoke with omitted hardware settings; separately simulate nonexistent or permission-denied serial device opening. Confirm the flash helper is never called.
- **Expected result:** NOT RUN, nonempty reason, exit 2, no request transmission, and unaffected host test suites.
- **Pass criteria:** Summary and process result distinguish unstarted checks from PASS and started FAIL.
- **Evidence:** Preflight summaries, stderr, exit statuses, mock call assertions.

### IT-008 - Evidence completeness and write failures
- **Requirement(s):** SWR-009
- **Type / execution:** IT, host x64.
- **Preconditions / setup:** Runner with simulated transport; isolated writable and failing evidence sinks.
- **Procedure:** Generate PASS, FAIL, and NOT RUN results; parse their structured summaries and verify required fields. Inject output-open and mid-write failures. Review host evidence linkage to the traceability mapping.
- **Expected result:** Complete outcomes contain case/SWR IDs, mode, configuration, environment, timings, firmware identity when supplied, transcript location, and failure/skip reason. Unavailable preflight fields are explicitly null/unknown, not invented. Write failures return exit 3 and a visible diagnostic.
- **Pass criteria:** No missing required metadata and no successful exit on evidence failure; simulated reports cannot be mistaken for real SVT evidence.
- **Evidence:** Parsed summaries, schema/field assertions, captured stderr and process results.

### SVT-001 - Real-target UART smoke validation
- **Requirement(s):** SWR-006, SWR-009, SWR-011
- **Type / execution:** SVT, STM8L051F3P6 plus PC runner.
- **Preconditions / setup:** All target prerequisites above, the verified flashed UART-enabled image, 115200 baud with PC5 TX/PC6 RX and internal HSI, safe electrical levels and no competing serial reader. A pre-UART image is insufficient.
- **Serial command / stimulus:** `RUN:SVT-001\n` after clearing input and ensuring a quiescent/reset target.
- **Expected UART response:** `TEST:SVT-001:PASS\n`; target-reported failure uses `TEST:SVT-001:FAIL:<reason>\n`.
- **Timeout:** 5 seconds overall; completion bound 6 seconds including host scheduling tolerance.
- **Procedure:** Record hardware and image identity; explicitly flash the compatible image if needed; reset/quiesce target; invoke the runner with exact port/baud/image ID/output settings; preserve report and raw transcript.
- **Expected result:** A fresh matching response produces the corresponding outcome and evidence, with real-target mode.
- **Pass criteria:** Matching PASS received before deadline, exit 0, and complete evidence from actual hardware. FAIL response, timeout, or post-start disconnect fails. Missing prerequisites is NOT RUN, never PASS.
- **Evidence:** Hardware/wiring description, flash log when applicable, firmware checksum/identifier, command, serial settings, timestamped UART transcript, JSON report.

### INS-001 - Layout ownership review
- **Requirement(s):** SWR-001
- **Type / execution:** INS, repository review.
- **Setup / procedure:** Compare implemented directories and README against the design; inspect includes and ignored generated paths.
- **Expected result / pass criteria:** All six ownership categories and shared helpers are present with meaningful content; target-only dependencies do not leak into portable headers; generated outputs are ignored.
- **Evidence:** Reviewed paths, reviewer/date, findings and disposition.

### INS-002 - Target prerequisite procedure review
- **Requirement(s):** SWR-008
- **Type / execution:** INS, documentation review.
- **Setup / procedure:** Walk the target procedure without equipment; check device access, wiring, firmware compatibility, and unavailable-prerequisite reporting.
- **Expected result / pass criteria:** Every missing prerequisite leads to explicit NOT RUN before invocation; documentation distinguishes the current UART-capable build from pre-UART images and never equates compilation with flashing or target execution.
- **Evidence:** Completed prerequisite checklist and remaining gaps.

### INS-003 - Traceability and result review
- **Requirement(s):** SWR-009
- **Type / execution:** INS, repository and evidence review.
- **Setup / procedure:** Join requirement IDs, module ownership, test IDs, and execution evidence; inspect each missing/unexecuted case.
- **Expected result / pass criteria:** Every requirement has verification coverage and every verification case has a result/evidence reference or explicit NOT RUN/BLOCKED explanation. No simulated result is called a target pass.
- **Evidence:** Reviewed traceability matrix and verification summary.

### INS-004 - Entry point and dependency review
- **Requirement(s):** None; supplementary inspection of retained development tooling.
- **Type / execution:** INS, configuration/documentation review.
- **Setup / procedure:** Compare README commands with presets/tasks; check Unity provenance, serial dependency pin, setup instructions, and real flash helper/output path. Verify the supported STM8 device selector without flashing.
- **Expected result / pass criteria:** Commands/tasks agree, dependencies are pinned, and Flash is explicit with no test dependency. No automatic hardware access occurs during build/test.
- **Evidence:** Reviewed configuration paths, dependency versions, selector reference, task graph.

### ANA-001 - Firmware memory allocation review
- **Requirement(s):** SWR-002
- **Type / execution:** ANA, host review of SDCC output and device documentation.
- **Setup / procedure:** Use the IT-001 image/map; identify vendor-documented code/data regions and stack constraints; compare segment placement and sizes; review example call depth and test-library exclusion.
- **Expected result / pass criteria:** No allocation exceeds or overlaps invalid device regions; host libraries are absent; stack allowance and remaining uncertainty are documented. Do not equate static map checks with measured runtime stack safety.
- **Evidence:** Datasheet/document revision, compiler/linker options, map extract, allocation table and analysis notes.

## Test protocol
- Request: ASCII `RUN:<test-id>` followed by LF; one request per process.
- Responses: `TEST:<test-id>:PASS` or `TEST:<test-id>:FAIL:<reason>` followed by LF; tolerate CRLF on input.
- IDs use letters, digits, and hyphens and must be registered. Failure reason is nonempty printable ASCII without CR/LF; remaining colons belong to the reason. No escape syntax is introduced.
- Debug records use `LOG:<message>` and cannot determine the result. Invalid bytes/records are captured safely in the transcript but not accepted as results.
- Maximum record: 256 bytes before LF. Oversized records are discarded through LF. Transcript cap: 1 MiB per attempt. Deadline checks remain active during discard/logging.
- Startup: operator verifies compatible firmware, ensures target quiescence/reset and exclusive serial access; runner clears queued bytes before requesting. Delayed responses from a previous external invocation remain a documented protocol limitation; no automatic retries.
- The approved extension includes the polling HSI/PC5/PC6 UART handler. Only one request may be outstanding; damaged input is discarded through LF. Initialization/TX failures stop main until reset, so the host may observe timeout rather than a failure response.

## Test execution summary
Executed on 2026-11-23 in the existing Linux x64 development container. Detailed
commands, versions, exits, prior failures and log paths are in
[verification.md](../../../tests/verification.md); ownership and case mapping are
in [traceability.md](../../../tests/traceability.md). The matrix above identifies
planned coverage; the outcomes below supersede its planning status.

SVT-001 was updated on 2026-11-29 from retained November 27 evidence. Its image
SHA256 is `1ed55dc3c4a9b394ecff543811123a61d893fe323ae4a5d7204ae81d04da8980`;
the corresponding build summary is
`build/evidence/builds-69a4711d-31aa-4de2-b243-e71f4abce0e5/summary.json`
(692 Flash bytes, six static RAM bytes). Earlier build results remain historical.

| Test ID | Result | Date/build | Evidence / notes |
|---|---|---|---|
| UT-001 | PASS | 2026-11-23 / GCC 13.3.0 | build/host/unit.log; repeated deterministic Unity output |
| UT-002 | PASS | 2026-11-23 / Python 3.12.3 | build/host/unit.log and regression.log |
| UT-003 | PASS | 2026-11-23 / Python 3.12.3 | build/host/regression.log; includes production 1 MiB cap |
| UT-004 | PASS | 2026-11-23 / GCC 13.3.0 | build/host/uart-unit.log and uart-regression.log; production firmware parser |
| IT-001 | PASS | 2026-11-23 / SDCC 4.2.0 | build/evidence/build-isolation-verified/summary.json and maps |
| IT-002 | PASS | 2026-11-23 / GCC + SDCC | Same evidence; both orders and zero sentinel invocations |
| IT-003 | PASS | 2026-11-23 / native | build/host/discovery.log; deliberate failures/empty selection return 8 |
| IT-004 | PASS | 2026-11-23 / native | build/host/discovery.log and regression.log |
| IT-005 | PASS | 2026-11-23 / simulated | build/host/runner.log; not target evidence |
| IT-006 | PASS | 2026-11-23 / simulated | runner.log; both 0.1-second attempts <= 1.1 seconds |
| IT-007 | PASS | 2026-11-23 / preflight | runner.log; build/evidence/target-prerequisites/summary.json |
| IT-008 | PASS | 2026-11-23 / simulated | runner.log; metadata and evidence failures |
| IT-010 | PASS | 2026-11-23 / native UART fake | build/host/uart-service.log and uart-regression.log |
| SVT-001 | PASS | 2026-11-27 / real target, 692-byte UART image | build/evidence/svt-001-20261127T145309Z-82ef4ca7-retry/{summary.json,uart.jsonl}; adjacent -flash.log and -firmware.sha256; exit 0, matching response in 0.018899650 s |
| INS-001 | PASS | 2026-11-23 / inspection | tests/traceability.md; implemented ownership and includes |
| INS-002 | PASS | 2026-11-23 / inspection | Target README and recorded unavailable prerequisites |
| INS-003 | PASS | 2026-11-23 / inspection | tests/traceability.md; all cases mapped, gaps explicit |
| INS-004 | PASS | 2026-11-23 / definitions review | CLI/task/pin/selector review; editor execution unverified |
| ANA-001 | PASS | 2026-11-23 / static scope | cmake/target-memory.md; UART extension: 672 Flash bytes, 6 static RAM bytes |

## Coverage / gaps
- Verified within specified host/static scope: SWR-001 through SWR-005, SWR-007, SWR-008.
- SWR-006, SWR-009 and SWR-011 now have real SVT-001 PASS evidence in addition to their recorded host/static checks. The withdrawn fresh-environment case is not an active acceptance gate; no fresh-environment PASS is claimed.
- Earlier hardware timeouts and the port-lock NOT RUN are preserved in tests/verification.md, followed by the successful November 27 invocation. No root cause for those earlier timeouts is inferred from the later PASS. Controlled failing host fixtures are intentional.
- Justified INS / ANA verification: ownership, documentation, traceability, task wiring, and static resource bounds need inspection/analysis in addition to executable checks where applicable.
- Remaining risks: native/SDCC semantic differences outside the smoke case, unmeasured runtime stack/timing/power, HSI tolerance, and the protocol's cross-invocation correlation limitation. Future hardware runs must recheck serial access, safe electrical levels and flashed image identity. SVT-001 PASS does not establish all-peripheral or electrical validation.