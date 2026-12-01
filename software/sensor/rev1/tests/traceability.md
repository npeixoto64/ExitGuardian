# Requirement and verification traceability

## Completion review: 2026-12-01

Tasks 7.1..7.3: final host (34/34), build, profile, resource, driver, RAM, UART-codegen and
static-stack checks pass freshly; README and verification updated. SVT-002..007, 6.3..6.6
are NOT RUN/BLOCKED (no stimulus, receiver or instruments; production not flashed). SWR-018..032
have host/build evidence only, except SWR-009/011/014 smoke covered by SVT-001 on the Debug
image. SWR-010 and IT-009 remain retired. Not archivable until the hardware gates run.
Progress 28/32.

## Hardware smoke update: 2026-12-01

Task 6.2 / SWR-008, SWR-009, SWR-011, SWR-014, SWR-030: Debug image (sha256
4b571eb0d7ac...) flashed on owner authorization and read-back verified; SVT-001 PASS on
run 2 (build/evidence/svt-001-20261201-debug-4b571eb0-run2); run 1 FAIL kept (target not
reset). Production image not flashed. SVT-002..007 NOT RUN. Progress 25/32.

## Observation harness update: 2026-12-01

Task 6.1 / SWR-006..009/030/031 complete on host: profile-aware stimulus/observation
evidence support for SVT-002..007 (tests/validation/observe.py, cases.json) with parser,
deadline, prerequisite and evidence-failure tests (IT-005..008-observation, UT-002-log,
IT-015-observation); no invented PASS replies and no production UART. 34 host entries
pass. SVT-002..007 remain NOT RUN. Progress 24/32.

## Final build regression update: 2026-12-01

Task 5.5 / SWR-002/003/012/013/017/030 complete on host/build: both-order builds, profile
policy, final maps and vectors, driver provenance (IT-011), RAM link-only (IT-012) and the
UART analysis (ANA-003, Debug build) pass freshly. ANA-004 stack: static estimate 184/256
bytes (Release) and 183/256 (Debug), tools/check_stack.py; measured high-water (task 6.6)
NOT RUN. Progress 23/32.

## Registration update: 2026-12-01

Task 5.4 / SWR-004..007 complete: discovery now enforces labels, timeouts, planned IDs
and source registration (IT-003). Fresh results: unit 15/15 and integration 13/13 pass;
controlled failures and an absent label return nonzero. Progress 22/32.

## Event composition update: 2026-12-01

Task 5.3 / SWR-020..022/024..029/031/032 complete on host: IT-013-events adds the
end-to-end mixed-gesture, busy discard/re-arm, ADC/radio/TX failure, no-ACK,
immutable-diagnostic and per-phase sleep-race cases over the real composed step. 28
host entries pass. Physical SVT-003/004/006/007 remain NOT RUN. Progress 21/32.

## Diagnostics complete: 2026-12-01

SWR-031 / task 5.1 complete as a host/build slice: the Debug image emits one LOG per
started packet (UT-013, IT-016 pass; SWR-011/014/015/016 smoke behavior retained via
UT-004/005, IT-010). Owner-approved SWR-030 delta: Debug omits sleep code. IT-015
and the resource gate pass (Release 7219, Debug 8180, 12 bytes free). No target
evidence; SVT-001 and SVT-004 NOT RUN. Progress 20/32.

## Diagnostics update (partial): 2026-12-01

SWR-031 / task 5.1 open. UT-013 and IT-016 pass on host (27 entries) for the
formatter and its coexistence with the SWR-011/016 smoke service. The Debug image
does not yet emit it: integration needs 197 more Flash bytes than are free, so it
is not linked and SWR-031 has no target evidence. Resource gate PASS on the
unchanged images (Release 7219, Debug 8062). Progress 19/32.

## Image identity update: 2026-12-01

Task 5.2 / SWR-003/008/009/030 complete as a host/tooling slice. Runner preflight
identifies the image profile and returns NOT RUN before serial traffic for Release or
unidentifiable images (IT-007); summaries carry checksum and profile (IT-008);
IT-015/IT-002 profile and isolation checks pass; INS-009 editor-task review shows no
flash dependency. Physical flashing and every SVT remain NOT RUN. Progress 19/32.

## Design review approval: 2026-12-01

Task 1.4 closed (18/32): owner approved pin safety, PC5/PC6 bias, UID range, radio
table, evidence boundaries and the design/test plan for SWR-018/019/023/026/030
(INS-008, INS-009, ANA-005 planning). No target verification is implied.

## R3 decision: 2026-12-01

SWR-026: RF output power +/-0.5 dB around 0 dBm approved (SVT-004/005/007,
ANA-005); no longer BLOCKED, still NOT RUN. SWR-023: owner states UID range tested;
SVT-004 retains the host-CRC comparison. Radio table approved by the owner. Task
1.3 closed (17/32); 1.4 open.

## Sensor main/sleep update: 2026-12-01

Task 4.5 / SWR-021/022/027..030 complete as an implementation slice. Production
main composes board, identity, sensor and radio with Wait/Halt through
platform_sensor_sleep; the validation image keeps the UART smoke loop without
sleep. IT-013-sleep-composition (idle Halt, timed Wait, edge at the sleep boundary
preserved, busy activity discarded), the two earlier IT-013 composition files and
25 host entries pass. IT-014/ANA-004 sleep and composition inspection (10
negatives per profile), profile checks, build isolation and the resource gate
pass: Release 7200 Flash/219 RAM, Debug 8043/221 (149 free). Wake, current,
stack high-water and all SVTs remain NOT RUN; Debug identity changed so SVT-001
must be re-run before any claim. Progress 14/32.

## SPI/radio recovery update: 2026-12-01

Task 4.4 / SWR-026/027/032 complete as an implementation slice. UT-012 (protocol,
10/10/300/100 ms boundaries), IT-013-radio-recovery (recovery with active LED,
stalled cleanup at exactly 100 ms, uncertain TX with no resend and no busy-input
replay) and 24 host entries pass. IT-014 SPI adapter inspection
(tools/check_sensor_spi.py, 8 negatives) and the two-profile resource gate pass
(Release 6933/246, Debug 7735/246). ANA-005 errata checklist recorded in
radio-configuration.md; STM8L errata sheet not available. Physical SPI/radio/RF
and stack remain NOT RUN; task 4.5 main/sleep composition pending. Progress 13/32.

## Fixed Debug battery update: 2026-12-01

SWR-025/030: owner requested a fixed Debug value instead of voltage measurement.
Debug selects a no-MMIO adapter, synthetic sample 1671 -> 2999 mV -> packet code
12 (3.0 V); Release retains real ADC measurement. UT-011-debug lifecycle/value
checks and all 23 host entries pass. IT-014 partial probe now PASS: Release
6933 Flash/246 RAM unchanged, Debug 7735/246 (551 Flash bytes saved, 457 free).
Release ADC inspection remains; Debug constant/no-ADC inspection and three
negative cases pass. Profile policy and strict change validation pass. See
verification.md for evidence and scope. No physical ADC claim from Debug;
progress remains 12/32 with SPI/main integration pending. Nothing flashed.

## Timer and probe resource update: 2026-12-01

SWR-020/022/028/030/032: full-width elapsed-value reuse and a bounded LED
threshold save 67 firmware Flash bytes per profile. Removing duplicate link
fixture calls/storage saves another 169 Flash and 42 RAM bytes per profile,
reported separately from production savings; all required symbols remain.
All 22 host entries and strict change validation pass. IT-014 partial-probe
gate remains FAIL: Release 6933 Flash/246 RAM, Debug 8286/250, 94 bytes over
budget. Evidence and limits are in verification.md. No adapter, feature or
profile-policy changes; task 4.4 stays open at 12/32. No hardware or flashing.

## SPI resource update: 2026-12-01

Task 4.4 / SWR-026/027/032 partial: real target SPI transfer/cancel draft replaces
the inert probe linkage. It compiles; final adapter/errata/composition checks are
pending. IT-014 resource gate FAIL: Release 7169 Flash/288 RAM, Debug 8522/292
(330 bytes over). Existing board/event/ADC inspection is not SPI verification.
All 22 native tests and strict change validation pass; raw results and scope are
in verification.md. Progress remains 12/32 after ADC composition completion.
Implementation paused at the resource gate; no hardware access or flashing.

## ADC composition update: 2026-12-01

Task 4.3 / SWR-025/032 complete as an implementation slice: IT-013-battery-sequence
passes fresh sampling, LED-off/radio-asleep ordering, changed sample/packet and
invalid/pending/late sample rejection with real portable sensor/radio modules.
Existing UT-008/011 and ADC assembly/negative checks remain supporting evidence.
Full IT-013, target accuracy and final main integration are not complete; no
hardware result is inferred. Progress 12/32, target sizes unchanged at 6824/8177
Flash bytes. See verification.md for commands and evidence boundaries.

## Battery quantization resource update: 2026-12-01

SWR-025/030: narrowing only the already-clamped quantization arithmetic saves
20 Flash bytes per profile, preserving all voltage boundaries and full-width
ADC conversion. UT-011 exhaustive checks plus high-value narrowing regressions
pass; all 21 native entries pass. IT-014 partial-probe gate now PASS with the
corrected ADC retained: Release 6824 Flash/278 RAM, Debug 8177/282 (15 bytes free).
Evidence is in verification.md. This supersedes the previous five-byte overflow,
not final firmware acceptance. Task 4.3 stays partial, progress 11/32; no flash.

## ADC correctness and resource update: 2026-12-01

Task 4.3 / SWR-025/032 remains partial. RM0031 review corrected ADC enable-before-
channel selection and required DMAOFF single-conversion setup. Reference settling
now waits five ticks within the unchanged 10 ms total budget. IT-014/ANA-004
generated ADC inspection and six negative cases pass per profile; UT-008/011/012
and IT-013-contracts pass (portable checks only). The required DMA-disable call
adds 28 bytes: partial probes are Release 6844 Flash/278 RAM and Debug 8197/282.
IT-014 resource gate is again FAIL, Debug 5 bytes over budget. Evidence is in
verification.md. This supersedes prior passing partial-probe fit, not the pending
composition or physical verification. Progress stays 11/32; implementation paused
at the resource gate, with no target access or flashing.

## Debug resource update: 2026-12-01

SWR-015/030: overflow-safe single-division baud rounding saves 123 Debug Flash
bytes while retaining the vendor-backed UART adapter and identical profile
compiler policy. UT-005 passes four cases including the 64-bit oracle and new
odd-baud boundaries; all 21 native entries and ANA-003 generated UART checks
pass. IT-014 partial-probe resource gate now PASS for both profiles: Release
6816 Flash/278 RAM, Debug 8169/282. Evidence and arithmetic rationale are in
verification.md. This supersedes the earlier Flash-overflow results, not final
sensor fit: Debug has only 23 bytes free before remaining implementation.
Task 4.3 is still partial, progress 11/32; no target execution or flashing.

## Radio optimization update: 2026-12-01

Task 3.6 / SWR-026/027/032: table-driven opcode/length selection and shared
dispatch/cleanup save 185 Flash bytes in both profiles without changing protocol,
timers, public layout, vendor sources, probe coverage or compiler policy. UT-012
passes 13 cases, with complete frame-length/read-dummy assertions and explicit
PA readback failure recovery; all 21 native entries pass. Evidence is recorded
in verification.md. IT-014 remains FAIL: ADC-inclusive partial probes now use
Release 6816 Flash/278 RAM and Debug 8292/282, still 100 Debug Flash bytes over
budget before remaining adapter/composition work. This supersedes earlier size
figures, not acceptance gates. Task 4.3 remains unchecked, progress 11/32, with
no hardware access or flashing.

## ADC resource gate blocked: 2026-12-01

Task 4.3 / SWR-025/032 is partial: the target ADC draft compiles but has not
completed adapter/composition verification. Adding it to the partial probe
produces Release 7001 Flash/278 RAM and Debug 8477/282. Debug exceeds the
8192-byte limit by 285 bytes, before remaining SPI/sleep/diagnostic work.
IT-014 resource gate FAIL; evidence and image hashes are in verification.md.
Implementation is paused for resource/design review, with 4.3 unchecked and
11/32 tasks complete. No hardware was accessed; no features or limits changed.

## Event adapter update: 2026-12-01

Task 4.2 / SWR-019/020/029: sensor_events.c implements EXTI1/2/3 and TIM4,
atomic snapshots/rearm and wake-clock restoration. IT-014 generated-vector,
ISR and critical-section checks PASS for both profiles; UT-006/007/008/012
and IT-013-contracts PASS. Evidence and limits are in verification.md.
OpenSpec progress is 11/32; sleep-entry composition and physical execution
remain unverified. Partial probes are Release 6487 Flash/298 RAM and Debug
7963/302, leaving only 229 Debug Flash bytes for remaining work.

## Board adapter update: 2026-12-01

Task 4.1 / SWR-018/026: src/platform/stm8/sensor_board.c implements GPIO/SPI
setup with the owner-confirmed unconnected production PC5/PC6 driven low.
IT-014/INS-008 setup-only inspection PASS in both profiles, including generated
pin masks, preload order, mode-0 SPI and negative fixtures. New partial probes:
Release 5572 Flash / 274 RAM; Debug 7048 / 278. Evidence is in verification.md.
OpenSpec progress is 10/32. This supersedes the earlier PC5/PC6 blocker and probe
sizes, not the outstanding interrupts, adapters, composition or physical checks.

## Portable radio update: 2026-12-01

Task 3.6 / SWR-026/027/032: src/app/radio.c and include/app/radio.h implement
the CC1101 transaction protocol. UT-012 PASS for twelve configuration, event,
deadline and recovery cases; all 21 host entries PASS. Full register/errata
worksheet: radio-configuration.md. Exact commands and evidence: verification.md.
The updated target-only link probe requires all three public radio symbols:
Release 4862 Flash / 275 static RAM bytes; Debug 6713 / 279. These supersede
earlier partial probe sizes below, not final-image or physical acceptance.
OpenSpec progress is 9/32. Board review (including production PC5/PC6 bias),
real target adapters, full IT-013/014, physical ANA-005/SVT and measured stack
safety remain outstanding. No hardware was accessed and no probe was flashed.

## Selective driver linkage: 2026-12-01

Owner-authorized resource follow-up for SWR-002/003/012/013/017/030:
CMakeLists.txt and tools/archive_stm8.py select individual functions from the
required vendor modules without editing vendor sources or changing profile
compiler settings. IT-011 retains all 22 modules/399 APIs and provenance checks,
and now includes selective/transitive linkage and constant-selection regressions.
IT-012 RAM routines and IT-001/002/015 build checks PASS; all 20 native tests PASS.
Evidence and exact commands are in verification.md. Current incremental probes
use Release 2780 and Debug 4631 Flash bytes, with unchanged 144/148 static RAM.
This supersedes the whole-object resource pause below, not the remaining sensor
implementation or hardware gates. No target execution, final-image fit or measured
stack safety is claimed; task completion remains 8/32.

## Window sensor lifecycle update: 2026-12-01

Task 3.5 / SWR-021/022/025/028/029: src/app/sensor.c implements the portable
lifecycle, with UT-008 PASS for nine cases including button-first arbitration
and no separate reed replay. All 20 current host tests pass. Radio completion
is injected; full IT-013 composition, real adapters and physical SVTs remain
NOT RUN. The former simultaneous-input selection question is resolved.
Current link-probe usage is Release 5903 and Debug 8111 Flash bytes; only 81
Debug bytes remain before outstanding radio/adapter/diagnostic work. This is
a resource-review risk, not a measured overflow or complete firmware fit.
Commands and raw evidence are indexed in verification.md. Hardware image
qualification and stack high-water remain outstanding.

## Window sensor implementation in progress: 2026-12-01

The add-window-sensor deltas are not fully implemented. Task 2.1 provides
Release/Debug profiles with identical compiler policy and Debug-only UART
linkage: CMakeLists.txt, CMakePresets.json, cmake/toolchain-stm8-sdcc.cmake and
src/main.c. tools/check_profiles.py and tools/check_builds.py verify SWR-002/003
and the build-isolation portion of SWR-030 through IT-001/002/015. IT-011
reverified SWR-012/013 driver availability/provenance. Exact commands and new
evidence are in verification.md. Release is an inert build scaffold, NOT a
sensor image; no hardware use is authorized by these results. SWR-011/014
remain present only in Debug; no new physical UART validation is claimed.
Profile-aware preflight, sensor behavior and remaining acceptance checks are
pending; historical PASS rows below do not establish window-sensor compliance.

Task 2.2 adds include/platform/sensor.h and tests/support/fake_sensor.c for
SWR-001/003/018/019/023/025/029. INS-001 portable-header inspection and
IT-013-contracts host checks passed (four cases); full IT-013 sensor composition
and IT-014 target behavior remain NOT RUN. See verification.md for commands.

Task 2.3: tools/check_sensor_resources.py and the excluded
tests/support/window_sensor_link.c fixture passed the early IT-014 link-only
resource check for SWR-002/013/030 (Release 3733, Debug 5941 Flash bytes).
Full IT-014 vectors/adapters and ANA-004 stack high-water remain unverified.

Task 3.1 / SWR-023: src/app/identity.c and src/platform/stm8/uid.c implement
boot-time CRC and the read-only owner-specified 12-byte range. UT-009 and its
Python oracle PASS; INS-008/IT-014 read-extent assembly inspection PASS for this
slice only. SVT-004 repeatability and actual factory UID provenance remain NOT RUN.

Task 3.2 / SWR-024/025: src/app/packet.c and include/app/packet.h implement
validated serialization and battery arithmetic. UT-010/011 PASS for exhaustive
field, rounding/clamp and ADC-code cases. Physical ADC sequencing/accuracy and
on-air packet checks remain NOT RUN.

Task 3.3 / SWR-020: src/app/inputs.c implements independent stable-input
debounce. UT-006 PASS, including unchanged sampled level with new edge
generation and uint32 tick wrap. Physical input timing remains NOT RUN.

Task 3.4 / SWR-022: button recognition in src/app/inputs.c passes UT-007
boundary/exclusivity/rearm tests. Full busy/startup composition (UT-008/IT-013)
and physical gestures (SVT-003) remain NOT RUN. Simultaneously eligible idle
reed/button events need an approved selection rule before task 3.5.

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