# Test Plan: integrate-stm8l-peripheral-drivers

## Test environment

### Host unit and integration tests
- Linux x64 in the existing development container; native compiler from the host
  preset, Unity for C and the existing Python test framework. Record actual tool
  versions with execution evidence.
- Build: `cmake --preset host` followed by `cmake --build --preset host`.
- Unit execution: `ctest --test-dir build/host -L unit --output-on-failure --no-tests=error`.
- Integration execution: `ctest --test-dir build/host -L integration --output-on-failure --no-tests=error`.
- UT-005 uses the actual private baud helper used by the patched USART driver.
  Native builds must not include ST register headers, invoke SDCC, or access
  serial/USB hardware. Target link fixtures are not native CTest entries.

### Target compilation and analysis without hardware
- Use the current firmware preset: SDCC STM8 medium model, C99, size optimization,
  and documented STM8L051F3P6 memory limits. Record the actual compiler/linker
  versions rather than assuming the historical version is unchanged.
- Build: `cmake --preset firmware` followed by `cmake --build --preset firmware`.
- Add explicit target-only link-check targets for IT-011 and IT-012 during
  implementation and record their exact invocation in verification evidence.
  They must not flash, reset, or contact a serial device.
- Preserve map, assembly, object/symbol inventory, image checksum, source
  identity, command logs, and link-fixture identity under a unique
  `build/evidence/` directory. Native/target build isolation reuses the existing
  `tools/check_builds.py` workflow and sentinel.

### Target validation
- Target: STM8L051F3P6; programmer: ST-Link V2; verify SWIM wiring and power.
- UART: internal HSI at nominal 16 MHz; PC5 TX to adapter RX, PC6 RX from adapter
  TX, common ground, compatible voltage levels, 115200 8-N-1, no flow control.
- Confirm exclusive access to a verified serial device; do not assume an old
  `/dev/ttyUSB0` assignment or voltage compatibility remains valid.
- Build and verify the migrated image and SHA256. Only after separate hardware
  authorization, flash with `bash tools/flash.sh build/firmware/firmware.ihx`
  if necessary; keep the flash log and checksum. Reset/quiesce before testing.
- No Flash-driver write/erase experiment is part of SVT-001. RAM fixtures are
  link-only evidence and must never be programmed as a build side effect.

## Test traceability matrix
Rows describe verification for this change, not historical results. Current
prerequisite outcomes are recorded below and in implementation-review.md.

| Requirement ID | Test ID | Type | Location | Status |
|---|---|---|---|---|
| SWR-012, SWR-001, SWR-009 | INS-005 | INS | Host, archive/source inspection | NOT RUN |
| SWR-013 | INS-006 | INS | Host, ST documentation/source inspection | NOT RUN |
| SWR-013, SWR-002, SWR-003 | IT-011 | IT | Host running target compiler/linker | PASS (intermediate import) |
| SWR-017, SWR-002 | IT-012 | IT | Host running target compiler/linker | NOT RUN |
| SWR-013, SWR-017 | ANA-002 | ANA | Target-generated code/map analysis | NOT RUN (RAM portion pending) |
| SWR-014, SWR-016, SWR-011 | INS-007 | INS | Adapter/vendor source inspection | NOT RUN |
| SWR-015 | UT-005 | UT | Host x64 | NOT RUN |
| SWR-015, SWR-016 | ANA-003 | ANA | Target-generated UART code analysis | NOT RUN |
| SWR-011, SWR-016 | UT-004 | UT | Host x64, existing parser tests | NOT RUN |
| SWR-011, SWR-014, SWR-016 | IT-010 | IT | Host x64, existing UART fake | NOT RUN |
| SWR-002, SWR-013 | IT-001 | IT | Host running target build | NOT RUN |
| SWR-003, SWR-013 | IT-002 | IT | Independent host/target builds | NOT RUN |
| SWR-002, SWR-013 | ANA-001 | ANA | Production image/map analysis | NOT RUN |
| SWR-006, SWR-009, SWR-011, SWR-014 | SVT-001 | SVT | Real STM8 target | NOT RUN |
| SWR-009 and all new requirements | INS-003 | INS | Traceability/evidence review | NOT RUN |

The existing native suites also rerun UT-001 (SWR-004), UT-002 (SWR-006),
UT-003 (SWR-007), IT-003 (SWR-004), IT-004 (SWR-005), IT-005 (SWR-005,
SWR-006), IT-006 (SWR-007), IT-007 (SWR-008), and IT-008 (SWR-009).
Their existing procedures and acceptance criteria remain authoritative; they
are regressions, not new case IDs. SWR-010/IT-009 remain retired.

## Test cases

### INS-005 - Provenance and license inspection
- **Requirements:** SWR-012, SWR-001, SWR-009.
- **Type / execution:** INS, host inspection; no device access.
- **Setup:** Original archive, recorded checksum, license PDF, source notices,
  adapted dependency and ordered patches. License review precedes integration.
- **Procedure:** Read the full bundled license and record applicable obligations
  and unresolved permissions. Verify release/component versions and archive hash.
  Reproduce adapted contents from original files plus patches in a disposable
  build directory; compare hashes with the dependency and account for every
  changed/added file. Inspect ownership/include documentation.
- **Expected / pass:** Permissions needed for the intended use are addressed,
  notices retained, hashes match, and SDCC versus baud changes are identifiable.
  Unresolved permission is BLOCKED; a content mismatch is FAIL.
- **Evidence:** License-review record, source/patch manifest, commands and hash
  comparison output. A reviewer records the conclusion, not merely PDF presence.

### INS-006 - Applicable driver inventory
- **Requirements:** SWR-013.
- **Type / execution:** INS, host document/source inspection.
- **Setup:** All 28 vendor source modules, DS9178, RM0031, device guards, explicit
  target source list and configuration headers.
- **Procedure:** Classify every module and relevant function/instance as
  applicable or excluded, citing document section/page or controlling device
  guard. Compare the approved list with build inputs and public declarations.
- **Expected / pass:** Every module is accounted for; every applicable API has an
  implementation; exclusions reflect device hardware, not compiler difficulties.
  `STM8L05X_LD_VL` is selected; ambiguous applicability blocks completion.
- **Evidence:** Reviewed inventory with citations and source-list comparison.

### IT-011 - Complete SDCC compilation and archive integration
- **Requirements:** SWR-013, SWR-002, SWR-003.
- **Type / execution:** IT, host running SDCC and linker; no target execution.
- **Setup:** Reviewed inventory, adapted sources, firmware preset, target-only
  symbol and compiler fixtures. Native test configuration remains independent.
- **Procedure:** Clean-build firmware and capture commands proving every
  applicable module is compiled. Compare expected functions with exported
  definitions; link bounded per-module fixtures including ITC/interrupt/intrinsic
  entry points and both standard/vendor header include orders. Check transitive
  archive resolution and inspect production member selection. In a disposable
  fixture, omit one required definition and confirm the verifier/linker fails.
- **Expected / pass:** No missing definition, stub, unsupported compiler branch,
  or unresolved symbol. Normal builds compile the full applicable inventory,
  production does not force unused members in, and the negative check is rejected.
  Do not require an all-functions image to fit into production Flash.
- **Evidence:** Compiler logs, inventory/symbol comparisons, link maps, fixture
  sources/configuration, negative-check failure, and successful actual checks.

### IT-012 - RAM execution path link harness
- **Requirements:** SWR-017, SWR-002.
- **Type / execution:** IT, host running SDCC/linker; never flashed automatically.
- **Setup:** Applicable RAM-dependent entry-point inventory, initialization/copy
  implementation, explicit RAM/load sections, target memory configuration.
- **Procedure:** Link the documented RAM initialization and every required
  RAM-dependent entry point into a target-only fixture. Capture maps, relocations,
  copy symbols, and generated code. Exercise the checker with a deliberately
  misplaced dependency and with a stack-overlapping allocation in disposable
  fixtures; both must be rejected. Analyze the valid fixture under ANA-002.
- **Expected / pass:** Every required symbol resolves with correct load/run
  addresses and copy bounds; code/data fit below 0x0300, Flash load image fits
  0x8000-0x9FFF, invalid fixtures fail, and ANA-002 supports the execution path.
  Mere link success with empty RAM qualifiers is not sufficient.
- **Evidence:** Valid/invalid fixture logs, map/symbol/relocation output,
  copy-path assembly and the associated ANA-002 report.

### ANA-002 - Compiler and RAM execution semantics
- **Requirements:** SWR-013, SWR-017.
- **Type / execution:** ANA, target code/map inspection on host.
- **Setup:** IT-011/IT-012 outputs, SDCC calling-convention documentation, ST
  operation preconditions and the final applicable API inventory.
- **Procedure:** Inspect CPU-register returns, stack balance, interrupt/trap
  return instructions, memory/address widths and volatile accesses. Trace every
  Flash-unavailable execution path through instructions, helpers, constants,
  caller/return addresses and enabled interrupt paths. Verify that initialization
  copies code linked for its runtime addresses before first use, Flash is
  restored before returning to Flash code, and RAM-data lifetimes do not overlap.
- **Expected / pass:** Each path has documented correct semantics and accessible
  code/data throughout; no unreviewed compiler fallback or Flash fetch remains
  during unavailable periods. A gap is FAIL or BLOCKED, not a waived API.
- **Evidence:** Annotated disassembly/map, memory budget, dependency/call-path
  table and documented initialization/interrupt preconditions. State explicitly
  that physical Flash execution and runtime stack high-water are not measured.

### INS-007 - UART migration contract inspection
- **Requirements:** SWR-014, SWR-016, SWR-011.
- **Type / execution:** INS, source inspection on host.
- **Setup:** Original adapter behavior, migrated adapter, actual vendor function
  bodies and public UART header.
- **Procedure:** Compare interfaces and trace clock checks, LSE enable detection,
  HSI trim preservation, bounded readiness waits, divider, remap masks, GPIO
  modes, USART disable/configure/enable ordering and control-register reset.
  Confirm no duplicate numeric register map. Verify receive uses a single SR
  snapshot before the vendor data read and all four error bits. Trace TXE/TC
  handling including an empty string and retained application fail-stop paths.
- **Expected / pass:** Every SWR-014/SWR-016 behavior is accounted for with code
  references; narrow typed status reads are distinguished from vendor setup and
  transfer calls. No unrelated clock, remap, or pin state is disturbed.
- **Evidence:** Before/after contract checklist with source references and
  findings. Unresolved vendor getter/remap semantics prevent PASS.

### UT-005 - Production baud rounding
- **Requirements:** SWR-015.
- **Type / execution:** UT, native x64, Unity, no ST device headers.
- **Setup:** Private production helper linked into the host test; valid range
  documented from USART constraints, including representable divisor limits.
- **Procedure:** Test 16000000/115200 -> 139; 16000000/1000000 -> 16;
  8000000/115200 -> 69; 8250000/500000 -> 17 (tie); and
  16000000/9600 -> 1667. Exercise minimum/maximum valid divisors, both sides of
  half-step boundaries, and large uint32 inputs whose rounded result fits.
  Reject zero baud/clock and nonrepresentable results per the private helper
  contract. Compare with a wider-integer rational reference and verify fixed
  known vectors so the oracle does not merely repeat production arithmetic.
- **Expected / pass:** All valid vectors select the nearest integer with ties
  upward, no truncation/overflow, and invalid inputs reject without division by
  zero. Confirm the patched USART implementation calls the tested helper.
- **Evidence:** Assertions, case vectors and exit status from
  `ctest --test-dir build/host -R '^UT-005$' --output-on-failure --no-tests=error`.

### ANA-003 - UART generated-code and baud review
- **Requirements:** SWR-015, SWR-016.
- **Type / execution:** ANA, SDCC-generated code inspection on host.
- **Setup:** Migrated firmware assembly, vendor sources, UT-005 results,
  configured HSI value and the existing adapter contract.
- **Procedure:** Trace the 16 MHz / 115200 calculation to divisor 139, BRR2=0x0B
  before BRR1=0x08. Inspect target widths/helper arithmetic. Count the worst-case
  readiness reads for never-ready, immediately-ready and last-permitted-read
  paths. Check RXNE-clear return, error-bit snapshot before DR consumption, TXE
  before each write and TC before success, including an empty string. Inspect
  initialization failure exits and vendor calls for hidden unbounded waits.
- **Expected / pass:** Correct register order/values, at most 65535 reads per
  wait and all contract paths preserved. Report nominal 115107.91 baud and
  -0.07994% error separately from oscillator tolerance and wall-clock timing.
- **Evidence:** Annotated code paths, count argument, arithmetic results and
  target compiler output; no claim that host arithmetic alone verifies SDCC.

### UT-004 - Existing parser regression
- **Requirements:** SWR-011, SWR-016.
- **Type / execution:** UT, host x64.
- **Setup:** Existing `tests/unit/test_validation.c` and portable parser.
- **Procedure:** Run the existing nominal/boundary/malformed/fragmented/overlong
  and receive-error cases, including recovery after a delimiter.
- **Expected / pass:** No PASS from damaged input; existing assertions all pass,
  CTest returns zero, and hardware is not accessed.
- **Evidence:** Focused UT-004 log and full unit-suite result.

### IT-010 - Existing UART service regression
- **Requirements:** SWR-011, SWR-014, SWR-016.
- **Type / execution:** IT, host x64 with existing UART fake.
- **Setup:** `tests/integration/test_validation_service.c` and production service.
- **Procedure:** Exercise idle, partial request, LF/CRLF, damaged line, wrong ID,
  recovery, and transmit-failure propagation using existing tests; add only
  missing relevant boundary coverage.
- **Expected / pass:** Exact response behavior and failure returns remain
  unchanged, assertions pass, and CTest exits zero. This is not an adapter MMIO
  or physical serial test.
- **Evidence:** Focused IT-010 log and full integration-suite result.

### IT-001 - Firmware build regression
- **Requirements:** SWR-002, SWR-013.
- **Type / execution:** IT, host running target build.
- **Setup:** Clean firmware configuration with reviewed vendor dependency.
- **Procedure:** Run the documented firmware configure/build and existing
  build-evidence workflow; verify a nonempty Intel HEX image and map are produced.
- **Expected / pass:** Zero exit, correct target compiler/definitions, complete
  image/map evidence, no native test libraries or hardware access.
- **Evidence:** Build logs, versions, source/archive/image identities and map.

### IT-002 - Native/target isolation regression
- **Requirements:** SWR-003, SWR-013.
- **Type / execution:** IT, independent native and target builds on host.
- **Setup:** Existing isolation checker and SDCC sentinel, separate output roots.
- **Procedure:** Run its firmware/host ordering and sentinel checks against the
  migrated source. Inspect native commands for absence of vendor register code
  and target-only fixtures; run native tests without an accessible SDCC.
- **Expected / pass:** Native configuration/build/tests invoke SDCC zero times;
  both caches retain their compiler identity and artifacts without cleanup.
- **Evidence:** Checker summary, sentinel count and both build logs/caches.

### ANA-001 - Production resource regression
- **Requirements:** SWR-002, SWR-013.
- **Type / execution:** ANA, image/map analysis on host.
- **Setup:** Actual production image/map and current memory checker.
- **Procedure:** Run
  `python3 tools/check_firmware.py build/firmware/firmware.ihx --map build/firmware/firmware.map`.
  Inspect archive-member selection, startup SP, static/RAM-code ranges, runtime
  helper contribution and deepest changed call chains. Extend the checker if
  RAM load/run sections require new area handling; do not weaken region checks.
- **Expected / pass:** All load bytes fit Flash; static data/runtime code stay
  below 0x0300; stack reservation remains 0x0300-0x03FF; no host dependency or
  forced unused archive member is present. Explicitly report unmeasured stack.
- **Evidence:** Checker output, allocation table, annotated map and size delta
  against a freshly identified pre-migration baseline when available.

### SVT-001 - Migrated UART smoke validation
- **Requirements:** SWR-006, SWR-009, SWR-011, SWR-014.
- **Type / execution:** SVT, actual STM8L051F3P6 with migrated image.
- **Setup:** Separately authorized hardware operation, verified electrical
  configuration, exclusive serial access, matched image/flash identity and reset
  or quiescence. Follow `tests/validation/README.md`.
- **Procedure:** Use the existing runner with `--test-id SVT-001`,
  `--port <verified-device> --baud 115200 --timeout 5`,
  `--firmware-id <image-sha256>` and a fresh `--output build/evidence/<unique-run>`.
  Send one request only; preserve logs and return code.
- **Stimulus:** `RUN:SVT-001\n` after flushing pre-request queued input.
- **Expected response:** `TEST:SVT-001:PASS\n`; an explicit FAIL is a test failure.
- **Timeout:** Five-second overall deadline plus one second host scheduling
  tolerance; unrelated input cannot extend it.
- **Pass:** Matching current-attempt PASS, exit zero and complete real-mode
  evidence for the migrated image. Missing preflight prerequisites are NOT RUN;
  post-start timeout/loss is FAIL. Historical or simulated PASS is insufficient.
- **Evidence:** `summary.json`, `uart.jsonl`, UTC time, exact stimulus/response,
  image/source/archive identity, flash log, port/settings and wiring details.

### INS-003 - Change evidence completeness
- **Requirements:** SWR-009, SWR-012, SWR-013, SWR-014, SWR-015, SWR-016, SWR-017.
- **Type / execution:** INS, host review.
- **Setup:** Spec, design, test plan, implemented modules and retained evidence.
- **Procedure:** Check every requirement-to-module-to-case-to-result link and
  every planned case outcome, including regression suites. Verify firmware and
  harness evidence identities are not confused and old results are preserved.
- **Expected / pass:** No missing case, undocumented failure, fabricated outcome
  or simulated-as-real claim. NOT RUN/BLOCKED cases and scope limits are visible;
  inspection PASS does not turn missing execution evidence into requirement PASS.
- **Evidence:** Updated traceability matrix and dated verification summary.

## Test protocol
Keep the existing protocol and runner. Requests use LF; firmware also accepts
CRLF. Responses are `TEST:<id>:PASS` or `TEST:<id>:FAIL:<reason>` with LF;
the existing runner tolerates CRLF. No new escaping or binary payload is added.
Startup/debug messages remain `LOG:` records, not test responses. Reject wrong
IDs, incomplete lines and malformed input; enforce existing buffer/transcript
bounds. Reset/quiescence and exclusive access remain required because the
protocol has no cross-invocation nonce. No retry or new production command is
introduced for link fixtures.

## Historical intermediate execution summary
On 2026-11-30, task 1.1's planning review completed and strict OpenSpec
validation passed. Task 1.2's full license reading and archive identity checks
identified source-distribution and host-helper licensing questions, subsequently
resolved for private STM8 development with independently authored host arithmetic.
See [implementation review](implementation-review.md) for clauses, hashes,
procedures and owner decisions. The 22-module import, compiler port and archive
integration now build; IT-011 passes for the intermediate source. The owner
approved correction of the discovered I2C divider defect; its separate patch and
21 target-compiled regression vectors pass, including an original-defect negative check.
RAM support and UART migration have not started. No hardware verification has
been executed for this change; final INS-003 remains NOT RUN.

| Test ID | Result | Date/build | Evidence / notes |
|---|---|---|---|
| INS-005 | NOT RUN | 2026-11-30; no migrated build | License prerequisite complete after owner confirmed private use; final import/notices and patch reproduction pending |
| INS-006 | NOT RUN | No migrated build | Final cited device/function inventory pending |
| IT-011 | PASS | 2026-11-30; intermediate import, not migrated firmware | build/evidence/it-011-20261130T112829Z-5e7d7a70/summary.json; 22 modules, 399 public definitions, header/CPU checks, missing-definition negative case and 21 I2C vectors |
| IT-012 | NOT RUN | No migrated build | RAM link fixture pending |
| ANA-002 | NOT RUN | 2026-11-30; intermediate import | Compiler/CPU portion and approved I2C correction pass; RAM-path analysis pending; earlier scope block resolved; see implementation-review.md |
| INS-007 | NOT RUN | No migrated build | Adapter migration pending |
| UT-005 | NOT RUN | No migrated build | Production helper and tests pending |
| ANA-003 | NOT RUN | No migrated build | UART code generation pending |
| UT-004 | NOT RUN | No migrated build | Regression execution pending |
| IT-010 | NOT RUN | No migrated build | Regression execution pending |
| IT-001 | NOT RUN | No migrated build | Target build pending |
| IT-002 | NOT RUN | No migrated build | Isolation check pending |
| ANA-001 | NOT RUN | No migrated build | Production map pending |
| SVT-001 | NOT RUN | No migrated build | New image, prerequisites and authorization required |
| INS-003 | NOT RUN | No migrated build | Final evidence reconciliation pending |

Other native regressions listed above are also NOT RUN for this change.

## Current execution summary (2026-11-30)

The preceding table preserves the intermediate task2.5 state. It is superseded
by the results below, including the subsequently authorized hardware run.
Source identities and exact
commands are retained in implementation-review.md and the named evidence.

| Test ID | Current result | Evidence / limitation |
|---|---|---|
| INS-005, INS-006 | PASS | Final six-patch reproduction, original54 identities,52 adapted source/header files; final inventory in implementation-review.md |
| IT-011 | PASS | build/evidence/it-011-20261130T114643Z-4ab9ff4f/summary.json;22 modules,399 definitions,CPU/header checks and negatives |
| IT-012, ANA-002 | PASS | build/evidence/it-012-20261130T114643Z-1b53be8f/summary.json and ram-execution.md; static analysis only |
| INS-007, ANA-003 | PASS | build/evidence/ana-003-20261130T114644Z-c241b8d7/summary.json and uart-review.md |
| UT-005 | PASS | build/evidence/ut-005-20261130.log; actual production helper, three Unity tests |
| UT-004, IT-010 | PASS | build/evidence/uart-boundaries-20261130.log; includes errored-LF recovery, simulated UART only |
| IT-001 | PASS | build/evidence/stm8l-final-clean-20261130.log; final migrated target image |
| IT-002 | PASS | build/evidence/builds-1124fd40-9ee1-4715-976f-82a1e2db3b0c/summary.json;zero SDCC sentinel invocations |
| ANA-001 | PASS | cmake/target-memory.md;3419 Flash bytes,6 static RAM,zero production RAM-code; stack high-water unmeasured |
| All native regressions | PASS | build/evidence/unit-20261130.log (5/5), integration-20261130.log (7/7), including discovery/failure checks |
| SVT-001 | PASS, real | build/evidence/svt-001-20261130-migrated-a7e4132c/summary.json and uart.jsonl;matching image adc8b017f286357acba5af766d873984c89d41233d16fa71e7317b07de0400b1,0.022647320s,exit0;adjacent authorization/preflight and successful flash-retry log |
| INS-003 final | PASS | tests/traceability.md and tests/verification.md reconciled;strict validation,software evidence and real transcript/image consistency checks pass |

Initial harness/patch/isolation failures remain retained and are explained in
implementation-review.md and ram-execution.md. None has been treated as a
physical-device result. Those software checks did not access hardware. The later
authorized real run above follows confirmed3.3 V levels,wiring,exclusive access,
successful production flash and user-confirmed reset. The initial sandbox USB
failure is retained separately;the single UART attempt passed.

## Coverage / gaps
- All six new requirements have explicit verification cases; affected foundation
  requirements retain their original IDs and regression coverage.
- INS covers license/provenance, hardware applicability and source/API migration.
  ANA covers compiler semantics, MMIO ordering, bounded loops and memory paths
  that cannot be established by hardware-independent unit tests alone.
- Physical validation is deliberately limited to the existing UART smoke case.
  It does not prove every peripheral, physical baud tolerance, all UART fault
  conditions, RAM Flash operations, stack high-water, or power consumption.
- SWR-017's acceptance is static placement/execution-path support; any claim of
  physically tested Flash operation requires separate authorized testing.
- Any unresolved license, inventory, memory-fit, or RAM-execution issue blocks
  the corresponding requirement and completion task. Do not remove an API to
  convert an unsupported port into a passing inventory.