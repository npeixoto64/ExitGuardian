# Requirement and verification traceability

## Current driver integration: 2026-11-30

This section supersedes current-status statements in the historical foundation
review below. Foundation requirements are retained in
openspec/specs/project-foundation/spec.md; the six additions are in
openspec/changes/integrate-stm8l-peripheral-drivers/specs/stm8l-peripheral-drivers/spec.md.
SWR-010 and IT-009 remain retired. Review by GitHub Copilot is evidence
inspection, not independent certification. No Git revision is available.

| Requirement | Implemented ownership | Verification and result |
|---|---|---|
| SWR-001 | Ownership READMEs, third_party/stm8l, target/private-helper boundary | INS-001 retained; INS-005/006 final PASS |
| SWR-002 | CMake/toolchain, check_firmware, optional RAM packer | IT-001, ANA-001 PASS;3419 Flash/6 static RAM, stack high-water unmeasured |
| SWR-003 | Separate build branches, check_builds, standalone UT-005 | IT-002 PASS;zero native SDCC/MMIO/target-fixture dependencies |
| SWR-004 | Counter and discovery/failure fixtures | UT-001, IT-003 PASS |
| SWR-005 | Controller and injected transport composition | IT-004, IT-005 PASS, simulated where applicable |
| SWR-006 | Protocol/runner and target handler | UT-002, IT-005 PASS;new real SVT-001 PASS |
| SWR-007 | Runner deadlines/bounds | UT-003, IT-006 PASS, host scope |
| SWR-008 | Prerequisite handling and target procedure | IT-007, INS-002 PASS;explicit electrical/wiring authorization retained |
| SWR-009 | Evidence records and this matrix | IT-008 PASS;INS-003 final review below;real flash/response identity retained |
| SWR-011 | Portable parser/service and migrated UART | UT-004, IT-010, IT-001, ANA-001, real SVT-001 PASS |
| SWR-012 | Vendor manifest, six patches, license and verifier | INS-005 PASS;54 baseline identities/52 adapted source-header files |
| SWR-013 | Device inventory, all22-module SDCC archive | INS-006, IT-011, ANA-002, IT-001/002, ANA-001 PASS;399 public definitions |
| SWR-014 | src/platform/stm8/uart.c, unchanged public interfaces | INS-007, IT-010 and migrated-image SVT-001 PASS |
| SWR-015 | stm8l_baud.c used by USART_Init, UT-005 | UT-005, ANA-003 PASS;139 with BRR2=0x0b then BRR1=0x08 |
| SWR-016 | Bounded vendor polls, saved SR and portable error handling | INS-007, ANA-003, UT-004, IT-010 PASS;including errored-LF recovery |
| SWR-017 | RAM object/copy/packer and linked caller fixtures | IT-012, ANA-002 PASS;317 RAM-code+68 data bytes, both negatives rejected;no physical Flash-operation claim |

Current case evidence is indexed in verification.md. All5 native unit and7
integration CTest entries passed. The 2026-11-30 real run is
build/evidence/svt-001-20261130-migrated-a7e4132c/: PASS, exit0,
0.022647320000032778 seconds,115200 8-N-1/no flow control on /dev/ttyUSB0.
Its adjacent preflight and flash-retry log bind it to the image SHA256
adc8b017f286357acba5af766d873984c89d41233d16fa71e7317b07de0400b1.
The initial sandbox USB-open failure is retained separately; it was not a UART
attempt. The one real UART request passed; no failed UART run was overwritten.

INS-003 acceptance review covers all16 active requirements: licensing gate
resolved before import; all modules classified by hardware; missing-definition
negative detects incomplete linkage; full RAM paths/copy/return/interrupt
preconditions and stack-overlap/Flash-dependency negatives retained; production
helper rounding and bounds tested; UART source/status/poll/TC behavior reviewed;
and fresh authorized physical PASS tied to the migrated image. No host result
is substituted for target execution. Existing19 cases plus INS-005/006/007,
IT-011/012, UT-005 and ANA-002/003 yield27 retained case IDs (including
supplementary INS-004). Physical peripheral coverage beyond UART, runtime stack,
power and oscillator tolerance remain outside the verified claims.

## Historical foundation review

Reviewed by GitHub Copilot on 2026-11-23 against the implemented files and
recorded commands. This is a code/evidence inspection, not independent
certification. Requirements and acceptance criteria remain in
`openspec/changes/stm8-project-foundation/specs/project-foundation/spec.md`.
Command details, environment, previous failures and remaining gaps are in
[verification.md](verification.md).

Task 5.4 was reconciled on 2026-11-29 against the retained 2026-11-27 real
SVT-001 PASS, matching flash/checksum records and independent build evidence.
The current result below supersedes the November 23 target timeout without
discarding that failed attempt. No new hardware operation was performed.

## Ownership and coverage

On 2026-11-29 the user withdrew SWR-010 and IT-009, including the dependency-pin
regression. Their IDs are retired and must not be reused. The active tables
below exclude them; dated execution evidence remains historical, not PASS.
INS-004 remains a supplementary inspection of retained development tooling.

| Requirement | Implemented ownership | Verification | Current scope/result |
|---|---|---|---|
| SWR-001 | Root README; src/app, include/app, include/platform, src/platform/stm8; tests/{unit,integration,support,validation}; .gitignore | INS-001 | PASS |
| SWR-002 | CMakeLists.txt, cmake/toolchain-stm8-sdcc.cmake, src/main.c, src/platform/stm8/output.c | IT-001, ANA-001 | PASS for build/static allocation; runtime unmeasured |
| SWR-003 | CMakePresets.json, application object library, tools/check_builds.py | IT-002 | PASS |
| SWR-004 | src/app/counter.c, tests/unit/test_counter.c, tests/support/failure | UT-001, IT-003 | PASS |
| SWR-005 | src/app/controller.c, tests/support/fake_output.c, tests/integration/test_controller.c, tests/integration/test_runner.py | IT-004, IT-005 | PASS |
| SWR-006 | tests/validation/protocol.py, runner.py, cases.json | UT-002, IT-005, SVT-001 | Host PASS; real SVT-001 PASS on 2026-11-27 |
| SWR-007 | tests/validation/runner.py, evidence.py; tests/unit/test_deadline.py | UT-003, IT-006 | PASS for specified host checks |
| SWR-008 | tests/validation/runner.py and README.md | IT-007, INS-002 | PASS for prerequisite handling/review |
| SWR-009 | tests/validation/evidence.py, this matrix and verification.md | IT-008, INS-003, SVT-001 | Host/review PASS; real PASS evidence and earlier unsuccessful attempts retained |
| SWR-011 | src/app/validation.c, validation_service.c, src/platform/stm8/uart.c, src/main.c | UT-004, IT-010, IT-001, ANA-001, SVT-001 | Host/static PASS; physical UART smoke PASS on 2026-11-27 |

## Case results and evidence

All paths below are workspace-relative. Generated logs remain under ignored
build directories; archive them before cleaning build output. There is no git
metadata in this workspace, so no revision identifier is claimed. Build-check
summaries include source/image SHA256 values and compiler/version logs.
UART extension regression is in `build/host/uart-regression.log` (12 entries
pass); its independent build/image evidence is in
`build/evidence/uart-build-isolation/summary.json`. Earlier logs below are the
preserved pre-UART baseline; they are not substituted for the updated image.

The passing target image has SHA256
`1ed55dc3c4a9b394ecff543811123a61d893fe323ae4a5d7204ae81d04da8980`.
Its build/source evidence is
`build/evidence/builds-69a4711d-31aa-4de2-b243-e71f4abce0e5/summary.json`
(692 Flash bytes, six static RAM bytes), not the earlier 672-byte image.

| Case | Result | Evidence |
|---|---|---|
| UT-001 | PASS, repeated | tests/unit/test_counter.c; build/host/unit.log; build/host/regression.log |
| UT-002 | PASS, repeated | tests/unit/test_protocol.py; build/host/unit.log; build/host/regression.log |
| UT-003 | PASS | tests/unit/test_deadline.py; build/host/regression.log; exact 1 MiB cap assertion |
| UT-004 | PASS | tests/unit/test_validation.c; build/host/uart-unit.log; malformed/fragmented/overlong/error recovery |
| IT-001 | PASS | build/evidence/uart-build-isolation/summary.json, command logs, firmware/firmware.ihx and firmware.map |
| IT-002 | PASS | Same summary/logs; separate host/firmware caches; sentinel_invocations = 0 |
| IT-003 | PASS | tests/integration/test_discovery.py; build/host/discovery.log; build/host/regression.log |
| IT-004 | PASS | tests/integration/test_controller.c; controlled integration failure in discovery.log |
| IT-005 | PASS, simulated | tests/integration/test_runner.py CompositionTests; build/host/runner.log includes UART/summary/call order |
| IT-006 | PASS, simulated | TransportFailureTests; runner.log includes measured 0.1-second silence/noise attempts, both <= 1.1 seconds |
| IT-007 | PASS | PrerequisiteTests; runner.log; build/evidence/target-prerequisites/summary.json (unstarted NOT RUN) |
| IT-008 | PASS, simulated | EvidenceTests; runner.log includes PASS/FAIL/NOT RUN metadata and write-error assertions |
| IT-010 | PASS, UART fake | tests/integration/test_validation_service.c; build/host/uart-service.log; idle, exact response, RX error, TX failure |
| SVT-001 | PASS, real target, 2026-11-27 | build/evidence/svt-001-20261127T145309Z-82ef4ca7-retry/summary.json and uart.jsonl; adjacent -flash.log and -firmware.sha256; matching PASS in 0.018899650 s, exit 0. Earlier FAIL/NOT RUN evidence preserved in verification.md |
| INS-001 | PASS | Ownership/include review and ignore rules recorded in verification.md |
| INS-002 | PASS for procedure review | tests/validation/README.md; real target smoke subsequently passed; no electrical measurement claim |
| INS-003 | PASS | This table covers all ten active requirements and 19 retained cases, including supplementary INS-004, with evidence or explicit limitations |
| INS-004 | PASS, definitions only | README/presets/tasks match; Unity 2.6.1 hashes and pyserial 3.5 pin checked; stm8flash -l includes stm8l051f3 |
| ANA-001 | PASS, static scope | cmake/target-memory.md; build/firmware/firmware.map and generated main.c.asm |

## Inspection findings

- INS-001: portable headers contain standard C types and project interfaces
  only. Device composition and fakes are selected by separate builds. Ownership
  READMEs and meaningful source/tests exist; build, venv and Python cache output
  are ignored. No source-control commit is implied by file presence.
- INS-002: user confirmed PC5 TX, PC6 RX, internal HSI and 115200 baud. Voltage
  measurements are not recorded. The November 27 flash/checksum and real serial
  evidence support the documented smoke result; the procedure still requires
  safe electrical levels for future runs. Missing prerequisites produce NOT RUN.
- INS-003: all evidence is labelled host, simulated or real/preflight. The
  default real-mode NOT RUN report has started=false and is not target execution.
  Logs include commands and versions; failed development checks and fixes are
  preserved in verification.md. Real target verification is limited to the
  specified SVT-001 smoke case, not all peripherals or electrical properties.
- INS-004: Flash points to a real helper and the correct firmware path. No test
  depends on it. The helper uses stlinkv2/stm8l051f3 only after HEX validation.
  Unity provenance/license and pyserial are pinned. Existing container base,
  apt repositories, stm8flash branch and OpenSpec latest are not immutable;
  reproducibility across future container rebuilds is not established here.

The withdrawn fresh-environment case is no longer an active acceptance gate.
SVT-001 is complete. Runtime stack, timing, power, native/SDCC
semantic differences and the protocol's cross-invocation correlation limitation
remain documented risks, not silently waived requirements.