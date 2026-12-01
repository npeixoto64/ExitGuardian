# Verification evidence

## Final regression and completion review (tasks 7.1..7.3): 2026-12-01

Option 3 chosen by the owner after the equipment blocker: complete 7.x with SVT-002..007
NOT RUN. All commands were run from /workspace; none touched hardware.

| Check | Command | Result | Evidence |
|---|---|---|---|
| Host suite | `ctest --test-dir build/host --output-on-failure --no-tests=error` | 34/34 PASS (16 unit, 18 integration) | build/evidence/window-final-host-20261201.log |
| Builds, both orders | `tools/check_builds.py --output ...` | PASS | build/evidence/builds-final-20261201 |
| Profile policy (IT-015) | `tools/check_profiles.py` | PASS | window-final-gates-20261201.log |
| Resource gate (IT-014) | `tools/check_sensor_resources.py` | PASS: Release 7219 Flash / 219 RAM, Debug 8180 / 221 | build/evidence/sensor-resources-final-20261201 |
| Driver completeness (IT-011) | `tools/check_stm8l_drivers.py` | PASS, 22 modules, 399 definitions | build/evidence/it-011-20261201T204444Z-92cfde9a |
| RAM link-only (IT-012) | `tools/check_stm8l_ram.py` | PASS | build/evidence/it-012-20261201T204446Z-577a2793 |
| UART codegen (ANA-003, Debug) | `tools/check_stm8l_uart.py` | PASS; physical UART beyond SVT-001 NOT RUN | build/evidence/ana-003-20261201T204452Z-8f831de6 |
| Stack (ANA-004) | `tools/check_stack.py` | PASS-WITH-ASSUMPTIONS, static: Release 184/256, Debug 183/256 | build/evidence/ana-004-stack-final-20261201 |
| Image hashes | `sha256sum` | Release e5f0e4ff22cdfb4e2b2aa84747aaf0268c4c85c8205d64b639ead766d759b96f; Debug 4b571eb0d7acf09adbffa33ccfbf30ec38048bdb435264f7c279ecb65f5472ed (identical to the flashed image) | build/evidence/window-final-gates2-20261201.log |

Retired IDs SWR-010 and IT-009 are not reused. Remaining NOT RUN or BLOCKED, all from missing
equipment or authorization: SVT-002..007 (stimulus/observation, radio receiver, logic analyzer,
current probe, RF analyzer, DMM, scope), the 6.5 measurements, measured stack high-water (6.6),
and production flashing (6.4, not authorized). Debug results never stand in for Release
ADC, sleep or power evidence. No regulatory, RF-accuracy or battery-lifetime claim is made.
Residual risks: PB7 (SO) and PB1 (GDO0) may float while the CC1101 sleeps (unmeasured); no
STM8L errata sheet in the repository; Debug has 12 Flash bytes free; the UID address
0x4865..0x4870 is owner-tested but absent from the repository datasheet and RM0031; stack
high-water is unmeasured; the +/-0.5 dB RF power limit may fail a typical unit (datasheet
typical for PATABLE 0x50 spans -1..+2 dBm).

## Equipment blocker (tasks 6.3..6.5): 2026-12-01

The owner stated that no additional hardware is available to observe the LED, operate the
button or reed switch, or receive raw radio packets and forward them to a second USB TTL
adapter. SVT-002..007 therefore stay NOT RUN (stimulus, radio-receiver, logic-analyzer,
current-probe, RF-analyzer, DMM and scope observations all missing); no result is inferred
from the host suite or from SVT-001. Only the SVT-001 UART smoke and the programming/read-back
recorded below were executed on hardware. Tasks 6.3..6.5 stay unchecked until the owner
adds equipment or accepts a reduced scope.

## SVT-001 on the flashed Debug image (task 6.2): 2026-12-01

Run 1 (build/evidence/svt-001-20261201-debug-4b571eb0): FAIL, `Timeout awaiting response`, zero
RX bytes in 5 s. The target had not been reset after programming, so the firmware was not
running. Retained as a failed preflight attempt. A passive capture while resetting through
ST-Link (`stm8flash -R`) then received `LOG:START\n` (10 bytes), confirming the PC5 TX path,
115200 8-N-1, and the running Debug image. Run 2
(build/evidence/svt-001-20261201-debug-4b571eb0-run2): `RUN:SVT-001\n` sent, `TEST:SVT-001:PASS\n`
received, PASS, exit 0, transcript in uart.jsonl, image sha256 4b571eb0d7ac... Electrical levels:
the owner confirmed 3.3 V target and UART levels, PC5 TX to adapter RX, PC6 RX from adapter TX,
common GND and SWIM on 2026-11-30, and that the PCB is connected to the USB TTL adapter on
2026-12-01; levels were not instrument-measured in this session. Equipment used: ST-Link V2,
FT232 USB TTL adapter. RF receiver, logic analyzer, current measurement and supply equipment
have not been confirmed, so SVT-002..007 and 6.5 stay NOT RUN until they are.

## Debug image flashed: 2026-12-01

On the owner's explicit instruction ("Flash it"), the Debug (validation) image
build/firmware-debug/firmware.ihx was programmed through ST-Link V2 with `bash
tools/flash.sh build/firmware-debug/firmware.ihx` (run outside the sandbox for USB access).
Identity: profile Debug, SHA256 4b571eb0d7acf09adbffa33ccfbf30ec38048bdb435264f7c279ecb65f5472ed,
8180 bytes at 0x8000, the same hash the resource gate recorded. stm8flash reported
`8180 bytes at 0x8000... OK`, exit 0, and a separate read-back `stm8flash ... -v` reported
`Verifing 8192 bytes at 0x8000... OK`, 8180 bytes verified, exit 0. Programmer seen: ST-LINK/V2
(0483:3748); FT232 serial adapter 0403:6001 as /dev/ttyUSB0. Retained under
build/evidence/hardware-20261201-debug/ (flash.log with both runs, firmware.sha256, the image,
map and firmware-profile.json). Flashing the production image (task 6.4) has not been
authorized and was not done.

## Observation evidence harness (task 6.1): 2026-12-01

Host-side only: no hardware was touched and nothing was flashed. Added
tests/validation/observe.py and extended tests/validation/cases.json with SVT-002..007
(mode observation, allowed profiles, UART rule, fixed capture time, and per-check
kind/limits taken from the approved criteria: startup LED 999..1001 ms, message LED
199..201 ms, carrier 868.0..869.0 MHz, RF power -0.5..+0.5 dBm with recorded conditions,
ADC error at most 0.05 V, timing +/-1 ms, shutdown 100 ms plus 1 ms, ADC/SPI 10 ms plus 1 ms,
TX 300 ms plus 1 ms, zero retransmissions). The harness never sends RUN, never writes to
the port, refuses a serial port for Release images and for UART-absent cases (exit 3),
reports NOT RUN for a missing or unidentifiable image, wrong profile, missing, incomplete
or invalid measurement (missing raw capture, undeclared instrument, unit mismatch,
missing RF conditions) or missing capture, BLOCKED for a missing approved criterion, FAIL
for an out-of-limit value, a LOG/expected mismatch, an inconsistent LOG payload, any TEST
line, a transport failure or the transcript cap; FAIL outranks BLOCKED, NOT RUN and PASS.
Capture uses a fixed deadline that LOG traffic cannot renew. runner.py now refuses these
cases (no RUN command exists). Evidence records IDs, command, image hash and profile,
a digest of 4 source folders/files, tool versions, equipment, stimuli, tolerances, per-check
results and raw-file hashes.

New host registrations (labels, 10-20 s timeouts): UT-002-log (LOG parser, 3 cases),
IT-005-observation (5), IT-006-observation (4), IT-007-observation (9), IT-008-observation
(6), IT-015-observation (1): 28 cases from tests/integration/test_observation.py. Five
mutations (accepting a production port, optional raw evidence, NOT RUN outranking FAIL, a
renewed capture deadline, an always-matching LOG check) each fail the suite; source
restored. `ctest --test-dir build/host --output-on-failure --no-tests=error --output-log
/workspace/build/evidence/window-observation-host-20261201.log`: PASS, 34 entries
(16 unit, 18 integration), including the strengthened discovery check. check_profiles and
check_builds (build/evidence/builds-7eba58b0-2766-47ff-afd0-458f5bfc6815/summary.json)
PASS. Simulated captures are not SVT evidence: SVT-002..007 are all NOT RUN. Flashing and
any real run need the separate authorization in task 6.2. Progress 24/32.

## Final builds, maps, regressions and stack estimate (task 5.5): 2026-12-01

Fresh runs on the current tree (no earlier PASS reused):

| Check | Result | Evidence |
|---|---|---|
| IT-001/IT-002/SWR-003: Release, validation and native builds in both orders, SDCC sentinel isolation | PASS | build/evidence/builds-47d94efa-2176-4dd2-a796-3329a5c3a120/summary.json |
| IT-015/SWR-030: compiler/linker policy, profile metadata, UART exclusion, flag and battery negatives | PASS | `python3 tools/check_profiles.py` |
| IT-014/ANA-004: final maps, Flash/RAM bounds, vectors, board/ADC/SPI/sleep/composition inspections | PASS | build/evidence/sensor-resources-22fd965c-bc8c-4a4f-81a3-dc15d9507ebb/summary.json |
| IT-011/SWR-012/013: driver provenance and completeness (22 modules, 399 definitions, both header orders, CPU entries, missing-definition negative) | PASS | build/evidence/it-011-20261201T195413Z-cefdd9c7 |
| IT-012/SWR-017: RAM load/run/copy and complete linked paths, two negative fixtures; link-only, never flashed | PASS | build/evidence/it-012-20261201T195415Z-0415bdef |
| ANA-003: UART generated-code and divisor 139 checks | PASS on the Debug build | build/evidence/ana-003-20261201T195424Z-9b85a1ca |
| tests/integration/test_stm8_archive.py (explicit SDCC archive test) | PASS (3 tests) | unittest output |

The first ANA-003 attempt used the tool's old default (the Release build, which no longer
has UART) and stopped with an error (build/evidence/ana-003-20261201T195416Z-65739d0f,
retained, not a result); the tool default now points at build/firmware-debug.

Final images (identity changes with any source change; SHA256 prefixes): Release 7219 Flash
bytes, 219 static RAM, e5f0e4ff22cd; Debug 8180 Flash bytes, 221 static RAM, 4b571eb0d7ac.
Both maps pass the Flash 0x8000..0x9FFF and static RAM below 0x0300 bounds. Linked
vectors, identical in both: IRQ9 GDO0 at 0x802C, IRQ10 reed at 0x8030, IRQ11 button at
0x8034, IRQ25 TIM4 at 0x806C, each a jump to its handler (Release targets 0x866A..0x8682,
Debug 0x8797..0x87AF); no duplicate or missing vectors.

Stack analysis (ANA-004, static estimate only): new tools/check_stack.py walks the
generated SDCC assembly, the SDCC stm8 library assembly and the recompiled __divulong,
with a stated 8-byte assumption for the _memset/_memcmp leaf routines, assuming no
interrupt nesting (no ITC priority calls exist) and 9 hardware-saved bytes per interrupt.
Worst foreground chain main -> sensor_app_step -> radio_poll -> transferred -> check_idle
-> command -> platform_radio_select -> GPIO_ResetBits; worst interrupt 18 bytes. Release:
166 + 18 = 184 of 256 reserved bytes (margin 72); Debug: 165 + 18 = 183 (margin 73).
Self-test of the arithmetic passes (`tools/check_stack.py --self-test`). Evidence:
build/evidence/ana-004-stack-20261201T195731Z-df742d98/summary.json (earlier
ana-004-stack-* directories are failed or intermediate runs). Limits: linear simulation
of pushes and frames, startup code before main not analysed, library C routines not built
with the library's own flags. This is not PASS for stack high-water safety.

Outstanding, kept separate: measured or instrumented worst-case stack depth on a
separately identified fixture (task 6.6) is NOT RUN. All SVTs, wake/halt, current, timing
and RF measurements are NOT RUN. Nothing flashed. Progress 23/32.

## Test registration and complete host suites (task 5.4): 2026-12-01

IT-003-discovery now also checks that every registered test has exactly one of the
unit/integration labels (UT- names unit, others integration), a positive TIMEOUT of at
most 30 s, a unique name, and that every planned ID is present (UT-001..013; IT-003..008,
IT-010, IT-013, IT-016), and that every tests/unit and tests/integration test_*.c/.py
source is referenced by tests/CMakeLists.txt (test_stm8_archive.py is explicit SDCC
only). A temporary unregistered test file made it fail and was removed. New registrations
in this change: UT-013, IT-013-radio-recovery, IT-013-sleep-composition,
IT-013-events, IT-016 (labels and 10 s timeouts via add_host_c_test); IT-007/IT-008 and
UT-003 gained cases or fixtures.

Fresh runs on 2026-12-01, not copied from earlier results: `ctest --test-dir build/host
-L unit --output-on-failure --no-tests=error --output-log
/workspace/build/evidence/window-host-unit-suite-20261201.log`: 15 of 15 pass.
`... -L integration ... window-host-integration-suite-20261201.log`: 13 of 13 pass.
Total 28 registered, no overlap. Controlled failure propagation: the failure fixture
(tests/support/failure) built in a temporary directory returns nonzero for the unit
and integration labels (`Expected 99 Was 1`, exit 8 each) and an absent label with
--no-tests=error also returns nonzero (exit 8); the same checks run inside
IT-003-discovery. Correction: the 5.3 section below reports the split as 14/14; the
actual split of its 28 entries is 15 unit and 13 integration. No hardware, nothing
flashed. Progress 22/32.

## End-to-end event composition (task 5.3): 2026-12-01

Added tests/integration/test_sensor_events.c (IT-013-events, integration label,
10 s timeout) and tests/support/fake_cc1101.[ch] (scripted CC1101 with opcode trace,
FIFO-load failure and GDO suppression). It runs the real sensor_app_step (sensor, input,
packet and radio modules) against fakes, in production mode (sleeping) or validation
mode (no sleep, LOG emitted). Nine cases: a button command and a reed transition
accepted in the same idle cycle for single/double/long x both reed directions (one
sample, one STX, button command and cause with the new reed state, no later reed
packet); busy-time reed/button activity discarded, a button held across re-arm
requiring release, then a fresh press sending exactly one more packet; Release ADC
failure sending nothing (no radio command, LED never on) with the next event working;
a failed pair event never resent while a busy third press is dropped and a later fresh
press sends one status packet; STX with no GDO never resent and a later event works;
no acknowledgement window (no SRX, RX flush or RX FIFO read opcodes, SPWD last, issued
within 20 ticks of STX with the LED still on, radio asleep); Debug LOG once per
attempt equal to the FIFO bytes while the packet stays unchanged under busy inputs,
no LOG for an ADC failure, one LOG (no STX) for a radio failure; sleep-boundary edge
injections during startup, battery sampling, radio activity and LED-only wait all
discarded or re-baselined with one sample and one STX. Idle-time sleep-race
preservation remains in IT-013-sleep-composition. Mutation checks (radio resending
after failure, dropping the held-button release rule, forcing status when a reed change
is present) each fail the new test; sources restored.

`ctest --test-dir build/host --output-on-failure --no-tests=error --output-log
/workspace/build/evidence/window-event-composition-host-20261201.log`: PASS, 28 entries
(15 unit, 13 integration). Resource gate PASS on the unchanged images (Release 7219,
Debug 8180). Fakes and instruction inspection only; no hardware, no flashing. Progress
21/32.

## Validation event diagnostics linked (task 5.1 complete): 2026-12-01

Owner chose to omit the sleep code from the Debug image (it polls UART RX and never
sleeps). Debug now compiles sensor_app.c with its sleep branch removed and sensor_events.c
without platform_sensor_sleep, via the existing STM8_UART_ENABLED macro (also passed to
sensor_core in firmware builds; host builds keep the sleep path and its IT-013 tests).
The Debug main now calls `validation_log_emit` after every started packet and fail-stops
if the UART write fails, like the existing smoke path. validation_log.c is a Debug-only
source (added to tools/check_profiles.py UART_SOURCES). tools/check_sensor_sleep.py is
profile-aware: Release keeps its 10 mutation checks; Debug requires no sleep adapter,
no wfi/halt, a sleep-free app step and the log-after-start loop order (8 mutations).

Results: 27 host entries pass (build/evidence/window-debug-diagnostic-host-20261201.log),
including UT-013, IT-016, UT-004, UT-005, IT-010 and the IT-013 sleep composition.
check_profiles PASS (flag and battery negatives). check_builds PASS
(build/evidence/builds-8f0f1789-f95a-4094-9f89-0f6a485f226b/summary.json). Resource gate
PASS (build/evidence/sensor-resources-263af17a-d056-4cc6-b7a5-eb56985125b3/summary.json):

| Image | Flash bytes | Static RAM | Flash free | SHA256 prefix |
|---|---:|---:|---:|---|
| Release | 7219 | 219 | 973 | e5f0e4ff22cd |
| Debug | 8180 | 221 | 12 | 4b571eb0d7ac |

Debug has only 12 bytes of Flash free; any further Debug growth needs another reduction
decision. Stack depth grew (40-byte log buffer in the call chain) and is unmeasured. The
blocking LOG write (about 3 ms at 115200) and the overrun-then-discard of a smoke request
that arrives during it still apply. Debug image identity changed again, so SVT-001 must
be re-run before any claim; SVT-001/004 and all target checks are NOT RUN. Nothing
flashed. Progress 20/32.

## Validation event diagnostics, partial (task 5.1, superseded by the section above)

Task 5.1 was unchecked at this point: the diagnostic is implemented and host-tested but not
linked into the Debug image because it does not fit in Flash. Added
src/app/validation_log.c (bounded `validation_log_format` and `validation_log_emit`,
no libc string calls, no allocation) and include/app/validation_log.h; the object is
not in any firmware source list. `sensor_app_step` now returns whether a packet
was started (+19 Flash bytes per profile). UT-013 (5 cases: all causes and the
SensorCause mapping, all 256 values in each byte position against a printf oracle,
zero/maximum payloads, every capacity from 0 to length+2 with guard bytes, invalid
arguments and emit failure) and IT-016 C (4 cases: five real events through the
real sensor, radio fake and smoke service with one LOG per attempt equal to the
FIFO bytes and the right cause, including two events with identical bytes and
different causes; LOG interleaved with valid, partial, UART-error, wrong-ID, CRLF and
repeated smoke requests with exactly the expected PASS lines and no TEST text in a
LOG; UART TX failure stops without replay; smoke-response failure still
propagates) pass, plus a Python runner case where LOG lines, stale and wrong-ID
responses never produce or block a result. 27 host entries pass
(build/evidence/window-validation-log-host-20261201.log); check_profiles and the
resource gate pass on the unchanged firmware sources:
build/evidence/sensor-resources-f88a6cd2-2c38-4535-8dfb-abcb15cfb81f/summary.json,
Release 7219/8192 and Debug 8062/8192 Flash bytes (130 free).

Measured blocker (temporary builds, reverted): linking the emit call into the Debug
main gives 8389 bytes, 197 over 8192. Also compiling a no-op platform_sensor_sleep in
Debug (Debug never sleeps) gives 8224, still 32 over, and would add a Debug-only
source difference that SWR-030 does not currently allow. No feature, spec behavior or
vendor code was trimmed. Two real limits remain even when integrated: the blocking
LOG write (about 3 ms at 115200) delays foreground polling, and a smoke request
arriving during it can overrun and is then discarded through its newline (runner
times out as FAIL, never a false PASS). SVT-001/004 on hardware NOT RUN. Progress
stays 19/32.

## Profile-aware image identity and preflight (task 5.2): 2026-12-01

The validation runner now identifies the flashed image before any serial access.
`--image <firmware.ihx>` is read with its adjacent firmware-profile.json (Release or
Debug) and cross-checked against the adjacent map's UART symbols
(tests/validation/image.py). A Release image, an unreadable or empty image, missing
or inconsistent metadata, or a metadata/map disagreement gives NOT RUN (exit 2),
started=false and no transport created. `--firmware-id` must now be the SHA-256 of an
image in build/firmware or build/firmware-debug; free-form identifiers are NOT RUN.
Summaries record the checksum and profile. The runner cannot read back what is on the
board, so the image argument remains the operator's assertion. tools/flash.sh prints
the image profile and checksum before flashing (warns if unknown; never blocks).
Editor tasks now have Release (Configure/Build/Flash) and validation (Configure
Validation, Build Validation, Flash Validation) sets; Target Validation takes the
image path and depends on nothing; no task depends on a flash task (tested).

Tests: IT-007 PrerequisiteTests (production image before serial traffic, seven
unknown/inconsistent identity cases, checksum selecting the built profile, task
dependency check) and IT-008/IT-005/IT-006/UT-003 updated to simulated images.
`ctest --test-dir build/host --output-on-failure --no-tests=error --output-log
/workspace/build/evidence/window-image-identity-host-20261201.log`: PASS, 25
entries. `python3 tools/check_profiles.py`: PASS. `python3 tools/check_builds.py`:
PASS, build/evidence/builds-4f72d828-dfdb-49ae-b556-20eacacb41fc/summary.json (the
first run exposed UT-003 still using a free-form id; fixed, not retained as a pass).
Real-mode check, no serial access: `.venv/bin/python tests/validation/runner.py --port
/dev/null --baud 115200 --image build/firmware/firmware.ihx` returned NOT RUN, exit 2
(build/evidence/svt-001-preflight-release-negative-20261201). Release c4a4d87d2886...,
Debug 5e7cce4ce577.... No SVT was run; nothing flashed. Progress 19/32.

## Design review approval (task 1.4): 2026-12-01

The owner approved the board pin safety, production PC5/PC6 bias, UID range, radio
table, evidence boundaries and the design and test plan. This is plan approval, not
target verification; every SVT remains NOT RUN. Residual risks carried to task 7.3:
PB7/PB1 may float while the CC1101 sleeps (unmeasured), no STM8L errata sheet, small
Debug Flash headroom (149 bytes). Progress 18/32. Nothing flashed.

## R3 and review decisions (task 1.3): 2026-12-01

Owner decisions recorded, not test results: RF output power is accepted within
+/-0.5 dB of the 0 dBm target (no supply, temperature or measurement point was
given; each result records them); the owner stated the UID range 0x4865..0x4870
was tested on the MCU and asked that it be trusted (no capture retained here;
SVT-004 still compares target bytes with a host CRC); the radio register table
was approved. Task 1.3 is closed and progress is 17/32. Task 1.4 stays open:
pin safety, production PC5/PC6 bias and the evidence boundaries have no explicit
approval yet. CC1101 datasheet typical output for PATABLE 0x50 spans -1..+2 dBm
(1 dBm at 3.0 V, 25 C), so a conforming unit may fail the +/-0.5 dB limit; that
would be a result. No power measurement was made. Nothing flashed.

## R1/R2 implementation review (tasks 1.1, 1.2): 2026-12-01

Reviewed src/app/sensor.c, inputs.c and the target rearm/snapshot adapter against
the resolved R1 (zero pending events, busy-time discard, silent reed re-baseline,
button release-before-rearm, GDO0/timers still serviced) and R2 (pair on second
short release, unpair for a long hold with no pair/single, third press discarded
when busy and a new gesture when freshly pressed in idle, startup inputs ignored,
silent reed baseline at startup completion, held button needs release).

| Clause | Code | Evidence |
|---|---|---|
| R1 busy discard, no replay | sensor_poll skips debounce in BATTERY/TRANSMITTING; no queue field | UT-008 busy_inputs_never_mutate_or_replay, ordering_and_busy_recovery; IT-013-radio-recovery case 3; IT-013-sleep-composition case 3 |
| R1 silent reed re-baseline, button release first | rearm(): platform_inputs_rearm, input_debounce_init, button_init(pressed) | UT-008 (stable_high, BUTTON_WAIT_RELEASE asserted); IT-013-radio-recovery |
| R1 GDO0/timers serviced while busy | sensor_app_step runs radio_poll every pass | IT-013-battery-sequence, IT-013-radio-recovery |
| R2 pair/unpair/single exclusivity and 400/2000 ms boundaries | button_poll | UT-007 (399/400/401, 1999/2000/2001, tick wrap) |
| R2 third press busy ignored, fresh idle press new gesture | busy discard plus rearm | new UT-008 third_press_busy_ignored_then_fresh_idle_press; UT-007 release_before_rearm |
| R2 startup ignore, silent baseline, held release | STARTUP phase then rearm() | UT-008 startup_ignore_and_held_release, wrap_and_recovery_completion |

One wording note: task 1.2 says "unpair only for a second long hold"; SWR-022 also
requests unpair for a first long hold ("Long press" scenario) and UT-007 covers
both. The code follows SWR-022; the task text is read as "unpair only, no pair or
single". No code change was needed; one test was added.

`ctest --test-dir build/host -R '^(UT-006|UT-007|UT-008|UT-012|IT-013.*)$'
--output-on-failure --no-tests=error --output-log
/workspace/build/evidence/window-r1-r2-review-20261201.log`: PASS, 8 entries.
This is host/fake evidence; SVT-002/003 target behavior is NOT RUN. Progress 16/32.

## Sensor main and sleep composition (task 4.5): 2026-12-01

src/main.c now composes the sensor in both profiles: board init, snapshot, boot
identity, sensor_app_init, interrupts, then a loop over the portable
sensor_app_step (src/app/sensor_app.c). Release sleeps; Debug (validation) keeps
the retained controller/UART smoke loop, passes may_sleep=false because UART RX
is polled, and is therefore not representative of production sleep current. The
STM8 adapter platform_sensor_sleep (sensor_events.c) refuses if any generation,
EXTI pending flag or (timed) tick changed since the snapshot. Halt masks
interrupts, stops TIM4 and halts; per RM0031 section 7.8.1 a pending flag makes
HALT a no-op and the ISR then runs on restore. Wait restores interrupts and issues
wfi, so an interrupt between the two is serviced first and the running 1 ms tick
bounds the sleep (up to 1 ms extra latency). RM0031 does not document wfi with
masked interrupts, so it is not relied on. radio_activity() makes the loop poll,
not sleep, during SPI transfers and SO-ready waits.

New tests/integration/test_sensor_app.c (IT-013-sleep-composition, 3 cases, real
sensor/radio/packet modules, fake platform): quiet idle halts every pass and
timed work waits; a reed edge injected at the sleep boundary refuses sleep and is
debounced, sampled and sent once; four reed/button edges injected during the busy
period are discarded without replay, re-baselined silently, and sleep resumes.
Two mutations (sleeping during an SPI poll; never requesting Wait) fail the test.
tools/check_sensor_sleep.py (wired into tools/check_sensor_resources.py) inspects
the generated code: lock before the stale checks, three EXTI flags plus four
counters and tick, single wfi/halt with the required neighbours, no rim/sim
in the function, main init order, and a no-sleep Debug call versus a sleeping
Release call; 10 mutations per profile are rejected.

`ctest --test-dir build/host --output-on-failure --no-tests=error --output-log
/workspace/build/evidence/window-sleep-composition-host-20261201.log`: PASS, 25
entries (14 unit, 11 integration). `python3 tools/check_profiles.py`: PASS.
`python3 tools/check_builds.py`: PASS,
build/evidence/builds-d7caafc0-9b6d-4bee-ab6d-bf779b95c14f/summary.json.
`python3 tools/check_sensor_resources.py`: PASS,
build/evidence/sensor-resources-3955808d-d7ee-4a77-b26d-50d0d0c2ffcf/summary.json.
The gate now also builds and bounds the real firmware images:

| Image | Flash bytes | Static RAM | Flash headroom | SHA256 prefix |
|---|---:|---:|---:|---|
| Release firmware | 7200 | 219 | 992 | c4a4d87d2886 |
| Debug firmware | 8043 | 221 | 149 | 5e7cce4ce577 |

The Debug image identity changed, so earlier SVT-001 PASS evidence does not apply
to it. Not run: wake/halt behavior, current, physical timing, stack high-water,
SPI on hardware (NOT RUN); polled SPI needs a loop pass at least once per active
ms, which the host and instruction checks do not measure. Nothing was flashed.
Task 4.5 complete, progress 14/32.

## SPI/radio recovery integration (task 4.4): 2026-12-01

No production firmware changed. Added tests/integration/test_sensor_radio_recovery.c
(IT-013-radio-recovery, integration label, 10 s timeout) composing the real sensor,
radio, input and packet modules with platform fakes and a scripted CC1101 reply
fixture. Three cases: (1) FIFO-load SPI error recovers by SRES/reconfigure/sleep
while the 200 ms LED is still on; radio ends ERROR (never DONE) within 100 ms of
failure, no STX, no SPI/CSn activity afterwards, the sensor re-arms only at LED
expiry, and a new event transmits once; (2) SO never ready: cleanup finishes at
exactly failure+100 ms (not at +99), before LED expiry, CSn released and reset
pins inactive, no retry; (3) STX without GDO: recovery ends 299..399 ms after STX, one STX total,
busy-time reed/button changes are silently re-baselined without replay, then a
fresh event transmits once. UT-012 boundary cases are unchanged.

New tools/check_sensor_spi.py (in tools/check_sensor_resources.py) inspects the
SDCC output of src/platform/stm8/sensor_spi.c: only SPI driver calls (no GPIO/CSn,
no interrupts); no backward branches; start status mask 0xf1, TXE and 48-byte
capacity, deadline recorded before the first byte; poll uses one status snapshot,
fault mask 0x70, 10 ms bounds, one byte per call and one abort path; abort disables,
reads DR then SR, resets/reinitializes mode 0/MSB/master/div16/soft NSS, leaves SPI
disabled and releases buffers. Eight mutations are rejected.

`cmake --build --preset host && ctest --test-dir build/host --output-on-failure
--no-tests=error --output-log /workspace/build/evidence/window-radio-recovery-host-20261201.log`:
PASS, 24 entries (14 unit, 10 integration). `python3 tools/check_sensor_resources.py`:
PASS, build/evidence/sensor-resources-28e7093d-ec16-48f4-ad1e-7226ad20b2fb/summary.json;
Release 6933 Flash/246 RAM (image 0cc795ec...), Debug 7735/246 (a1e1e8d6...), both
unchanged. `openspec validate add-window-sensor --strict`: PASS. ANA-005 errata
checklist is in tests/radio-configuration.md. Limits: fakes and generated assembly
only; the polled adapter needs prompt foreground polling from task 4.5; physical
SPI, CSn, SO-ready and RF behavior are NOT RUN; no STM8L errata sheet was available.
No hardware access or flashing. Task 4.4 complete, progress 13/32.

## Fixed Debug battery source: 2026-12-01

Owner explicitly requested removal of Debug battery measurement in favor of a
fixed value. This supersedes the earlier UART-only profile difference. Debug
now selects src/platform/debug/sensor_battery.c instead of the STM8 ADC adapter;
Release source and behavior are unchanged. The fixed adapter returns synthetic
sample 1671 immediately: existing arithmetic gives 2999 mV and packet code 12
(3.0 V). No ADC, reference-buffer or peripheral-clock calls occur. Start/poll/
cancel ownership and the shared sensor lifecycle remain, including caller timeout
handling; Debug has no physical conversion or reference-startup wait.

`cmake --preset host && cmake --build --preset host` and focused UT-011/UT-011-debug:
PASS. The new hardware-free unit test checks repeatable packet value, immediate
completion at several timestamps, busy start rejection, cancellation and invalid
polls. No native build compiles the STM8 ADC adapter.
Full suite: `ctest --test-dir build/host --output-on-failure --no-tests=error
--output-log /workspace/build/evidence/fixed-debug-battery-host-20261201.log`:
PASS, 23 entries (14 unit, 9 integration).

`python3 tools/check_sensor_resources.py`: PASS, retained at
build/evidence/sensor-resources-a51b8ee4-eacd-4787-995c-8878a236662d/summary.json.
Both profiles pass map/image and board/event checks. Release retains all six
ADC inspection negatives. Debug inspection requires fixed sample 1671, no
external hardware calls and no ADC driver symbols; three negatives reject a
changed sample, injected ADC call and ADC linkage. This is generated-code
inspection, not physical execution or complete SPI verification.

| Partial sensor probe | Flash bytes | Static RAM | Flash headroom |
|---|---:|---:|---:|
| Release, measured battery | 6933 | 246 | 1259 |
| Debug, fixed battery | 7735 | 246 | 457 |

Debug saves 551 Flash bytes and 4 static RAM bytes relative to b5bd8293; Release
is unchanged. `cmake --preset firmware`, both profile builds and
`python3 tools/check_profiles.py`: PASS, including compiler-flag and missing
Debug battery-source negatives. These firmware executables remain scaffolds
(312/2295 bytes), not the sensor probes or final application. Strict OpenSpec
validation passes after reconciling active requirements and plans.

The partial resource blocker is cleared, not final firmware acceptance. Progress
stays 12/32; task 4.4 SPI inspection/composition and task 4.5 main/sleep integration
remain incomplete. Debug cannot establish real battery voltage, ADC fault/timing
behavior or Release loading/current. No target access, flashing or stack-high-water
claim. Historical ADC-in-Debug results below apply to their earlier images only.

## Timer and probe size reduction: 2026-12-01

Owner-requested reduction retains full-width elapsed-time arithmetic while
reusing the accepted-edge subtraction in button_poll, the TX subtraction in
radio_poll (resetting its cached value when STX starts in the same call), and
the lifecycle subtraction in sensor_poll. The selected LED duration is narrowed
to uint16_t because its only values are 200 and 1000; elapsed time remains
uint32_t. These firmware changes save 67 Flash bytes per profile.

Separately, window_sensor_link.c no longer directly exercises packet/debounce/
gesture APIs already pulled in by sensor_poll, nor retains duplicate fixture
storage or a driver function-pointer table. The radio-start probe uses the
sensor packet; ITC_GetCPUCC remains explicitly linked. The unchanged resource
checker still requires every previously required symbol in both profiles.
This fixture-only cleanup saves 169 Flash bytes and 42 static RAM bytes per
profile; it is not a production firmware optimization.

`cmake --build --preset host && ctest --test-dir build/host --output-on-failure
--no-tests=error --output-log /workspace/build/evidence/window-size-reduction-host-20261201.log`:
PASS, all 22 entries (13 unit, 9 integration). Existing exact-boundary, tick-wrap,
radio and battery-sequencing checks pass. Strict OpenSpec validation passes.

`python3 tools/check_sensor_resources.py`: FAIL (exit 1), retained at
build/evidence/sensor-resources-b5bd8293-d6f9-48e0-8327-fb3f720748d0/summary.json.
Both profiles compile/link and retain required symbols. Release map/image and
board/event/ADC checks pass; Debug board/ADC checks pass before image bounds
reject address 0xA000. Compared with the SPI draft baseline 38b1c5c7, each
partial probe saves 236 Flash bytes total:

| Reduced SPI-inclusive partial probe | Flash bytes | Static RAM | Outcome |
|---|---:|---:|---|
| Release | 6933 | 246 | PASS |
| Debug | 8286 | 250 | FAIL: 94 bytes over 8192 |

Intermediate fixture-only evidence: sensor-resources-2a2275c7-193a-4be1-b693-0f04f4f1e607
(7000/8353 Flash). Larger shared-timer, CRC and quantization experiments and
the two-byte parser experiment were discarded; their behavior is unchanged.
No vendor source, compiler/profile policy, hardware adapter, deadline or feature
was changed. SPI verification, final composition and stack high-water remain
incomplete; this is not runnable sensor firmware. Task 4.4 stays open, progress
12/32, with the resource gate still blocking further integration. No flashing.

## SPI draft and resource pause: 2026-12-01

Task 4.4 remains unchecked. Added src/platform/stm8/sensor_spi.c and replaced
the link probe's inert SPI source with it. The draft validates buffer/length
and initial status, retains buffers, sends the first byte at start and advances
one received byte per poll. A single 10 ms budget covers the entire 1..48-byte
transfer; completion requires all receive bytes, TXE set and BSY clear. Faults
cancel rather than replay. Cancellation disables SPI, reads DR then SR, resets
the peripheral (including stale CRCERR), restores mode-0/MSB/master/div16/software
NSS, and releases buffer ownership. CSn remains owned by the radio protocol.

This target-only draft compiles but has not completed SPI instruction/errata
inspection, adapter fault verification, or final event-loop integration. Final
composition must continue foreground polling during an active short transfer;
sleeping until the next 1 ms tick per byte cannot meet the whole-buffer deadline.
The portable radio's GDO/ready/cleanup logic remains unchanged. The old inert
support source remains on disk but is no longer linked. Neither probe is runnable
sensor firmware. Do not flash them.

`cmake --build --preset host && ctest --test-dir build/host --output-on-failure
--no-tests=error --output-log /workspace/build/evidence/window-spi-draft-host-20261201.log`:
PASS, 22 entries (13 unit, 9 integration), including the newly added ADC
composition cases. Native tests do not compile or execute the target SPI adapter.
Focused ADC evidence: build/evidence/window-adc-composition-20261201.log.
`openspec validate add-window-sensor --strict`: PASS.

`python3 tools/check_sensor_resources.py`: FAIL (exit 1), retained at
build/evidence/sensor-resources-38b1c5c7-e6f6-4fdc-a9ee-ca54f0ae001e/summary.json.
Both profiles compile/link; Release map/image and existing board/event/ADC
checks pass. Debug passes board/ADC inspection then fails the image bound at
0xA000. These checks do not yet establish SPI adapter correctness.

| SPI-inclusive partial probe | Flash bytes | Static RAM | Outcome |
|---|---:|---:|---|
| Release | 7169 | 288 | PASS |
| Debug | 8522 | 292 | FAIL: 330 bytes over 8192 |

The first SPI draft before peripheral-reset cleanup is retained in
sensor-resources-057fcbe4-df31-48fd-b88d-abb6e0b93e68 (7163/8516 Flash).
No feature, profile flag, vendor source or capacity limit was changed. Progress
is 12/32 with 4.3 complete and 4.4 partial; implementation pauses at the resource
gate before further SPI/sleep/main/diagnostic work. Stack high-water and physical
SPI/ADC/radio behavior remain unverified. No hardware access or flashing.

## ADC composition slice completed: 2026-12-01

Task 4.3 is complete as an implementation slice, not physical qualification or
final-main integration. IT-013-battery-sequence links the real sensor, inputs,
packet and radio modules with platform fakes and a scripted CC1101 response
fixture. It asserts each fresh sample begins with LED off and radio asleep,
ADC cleanup precedes LED/radio wake, encoded bytes match two different samples,
and a subsequent accepted event takes a new sample. Pending-at-10 ms, invalid
0/4096 samples and valid-but-late-at-11 ms results cause no radio wake or packet.
This supplements UT-008/011 and the retained ADC target-assembly inspections;
it does not execute MMIO or prove electrical sleep/current/voltage accuracy.

`cmake --preset host && cmake --build --preset host --target
sensor_battery_sequence_tests && ctest --test-dir build/host -R
'^IT-013-battery-sequence$' --output-on-failure --no-tests=error`: PASS,
two cases, registered with integration label and 10-second timeout.
Target code is unchanged from the passing corrected-ADC resource evidence
sensor-resources-b67804a3-d68b-43b7-8b19-1e01e0fb8e7e (6824/8177 Flash).
Progress advances to 12/32. SPI adapter, final composition and recovery-path
integration remain tasks 4.4/4.5; full IT-013 remains incomplete. No flash.

## Bounded battery arithmetic reduction: 2026-12-01

Owner-requested reduction changes battery_quantize in src/app/packet.c to use
16-bit arithmetic only after its existing 32-bit clamps. The remaining input
is 1801..3299 mV, so `(uint16_t)millivolts - 1750u` is 51..1549 and division
by 100 preserves every quantization boundary. ADC-to-millivolt conversion still
uses the original 32-bit numerator and division. Corrected ADC enable ordering,
DMAOFF and five-tick settling remain intact; no vendor, probe or flag changes.

`cmake --build --preset host && ctest --test-dir build/host --output-on-failure
--no-tests=error --output-log /workspace/build/evidence/battery-quantize-reduction-host-20261201.log`:
PASS, all 21 entries. UT-011 retains its exhaustive 0..65536 mV sweep, all valid
ADC-code oracle comparisons and UINT32_MAX case; added values with low 16 bits
of 0, 1800 and 1850 verify that clamping precedes narrowing.

`python3 tools/check_sensor_resources.py`: PASS, evidence retained at
build/evidence/sensor-resources-b67804a3-d68b-43b7-8b19-1e01e0fb8e7e/summary.json.
Both profiles pass map/image, board/event/ADC inspections and negative checks.

| Corrected ADC-inclusive partial probe | Before Flash | After Flash | Static RAM |
|---|---:|---:|---:|
| Release | 6844 | 6824 | 278 |
| Debug | 8197 | 8177 | 282 |

This saves 20 bytes in each profile and supersedes the five-byte overflow below.
Debug has only 15 Flash bytes free; this is not final sensor firmware fit.
Task 4.3 remains partial, progress 11/32; remaining SPI/sleep/composition and
diagnostics must still pass resource gates. No hardware access or flashing.

## ADC setup corrections and resource pause: 2026-12-01

Continued task 4.3 after the owner requested implementation. RM0031 Rev15
pp205, 210..212 and 220..222 confirm that VREFINT is an internal fast channel
using SMP2, enabled through TRIGR1.VREFINTON. ADC_SQR1 must be written after
ADON, and single conversion requires DMAOFF=1. The draft selected the channel
before ADON and left DMAOFF cleared. sensor_battery.c now enables ADC before
calling ADC_DMACmd(DISABLE) and ADC_ChannelCmd(Vrefint, ENABLE). No vendor
source or compiler setting changed. RM0031 p212 also confirms the factory
VREFINT conversion byte is unavailable on STM8L05xx; none is read or invented.

DS9178 Rev4 pp79..80 specifies reference startup up to 3 ms, buffer startup
up to 10 us, reference sampling up to 10 us, and ADC wakeup up to 3 us.
The adapter retains HSI/2 = nominal 8 MHz and 192-cycle sampling (24 us), but
now waits five tick increments from preparation before starting conversion.
Four increments could be only just over 3 ms, less preparation overhead;
five give another tick of margin. The original total 10 ms deadline is unchanged.
Physical timing/accuracy, foreground scheduling latency and final sleep/radio
ordering still require composition analysis and target validation.

Added tools/check_sensor_battery.py to the two-profile resource gate. It checks
generated ADC enable/channel/DMA order, GPIO preconditions, clock, 12-bit mode,
sampling group, startup/deadline constants, 32-bit elapsed subtraction, result
range checks and converter/reference/clock cleanup. Six negative mutations per
profile reject wrong enable ordering, prescaler, sampling, cleanup, settling
delay and missing DMAOFF configuration. This is inspection, not target execution.
No STM8 simulator was installed; native tests do not compile target adapters.

`cmake --build --preset host && ctest --test-dir build/host -R
'^(UT-008|UT-011|UT-012|IT-013-contracts)$' --output-on-failure --no-tests=error
--output-log /workspace/build/evidence/window-adc-host-20261201.log`: PASS,
four entries. These cover portable arithmetic, 9/10/11 ms battery boundaries,
ordering, busy handling and radio behavior, not physical ADC conversion.

`python3 tools/check_sensor_resources.py`: FAIL (exit 1), final evidence
build/evidence/sensor-resources-652a4f44-374c-4fb5-98cc-c9729d11d0d0/summary.json.
Both profiles compile/link and pass ADC inspection plus six negatives each.
Release map/image/board/event checks pass. Debug board and ADC checks pass,
then the image check rejects address 0xA000. The required DMAOFF API adds
28 Flash bytes; RAM is unchanged.

| ADC-inclusive partial probe | Flash bytes | Static RAM | Outcome |
|---|---:|---:|---|
| Release | 6844 | 278 | PASS |
| Debug | 8197 | 282 | FAIL: 5 bytes over 8192 |

Pre-DMAOFF evidence sensor-resources-99f756f9-2045-4868-8879-b4afb4dc6c20 passed
at 6816/8169 bytes, but does not validate the final corrected ADC configuration.
This new failure supersedes the earlier passing partial-probe size below.
Task 4.3 remains unchecked (11/32 complete), with full composition checks still
pending. Implementation pauses at the required resource/design gate before SPI,
sleep or final main integration. Keep the correctness fixes; do not remove
DMAOFF or other required behavior to fit. No hardware access or flashing.

## Debug baud-size reduction: 2026-12-01

Owner-requested Debug reduction changes only the project-owned baud helper and
its tests, not vendor sources, UART configuration APIs, profile flags or probe
coverage. stm8l_baud_divisor now computes
`quotient = (clock_hz - baud + baud / 2) / baud`, accepts 15..65534, and returns
quotient + 1. Zero baud and clock_hz < baud return zero first; these cannot have
a representable divisor of at least 16. The numerator is clock_hz minus
ceil(baud/2), so it neither underflows nor overflows after that guard. Adding
one after division equals floor((clock_hz + floor(baud/2))/baud) without forming
the potentially overflowing sum. This preserves nearest rounding, upward ties,
odd-baud boundaries and the 16..65535 representable range.

This removes a remainder operation and saves 123 Flash bytes in the Debug probe.
An initial quotient-times-baud remainder experiment passed arithmetic tests but
added 43 bytes and was discarded. Release and static RAM are unchanged.

`cmake --build --preset host --target stm8l_baud_tests && ctest --test-dir
build/host -R '^UT-005$' --verbose --output-on-failure --no-tests=error
--output-log /workspace/build/evidence/debug-baud-optimized-ut005.log`: PASS,
four cases, including all existing half-step sweeps/wide 64-bit oracle checks
and explicit odd-baud half-step/minimum/maximum divisor boundaries.
`cmake --build --preset host && ctest --test-dir build/host --output-on-failure
--no-tests=error --output-log /workspace/build/evidence/debug-baud-optimized-host.log`:
PASS, all 21 native entries.

`python3 tools/check_sensor_resources.py`: PASS, both profiles, retained at
build/evidence/sensor-resources-cbbe32f8-fe98-4dd4-a5ae-63f65f0a76bc/summary.json.
Map/image bounds, required symbols, board/vector/critical-section inspections
and their negative checks pass in both profiles.

| ADC-inclusive partial probe | Before Flash | After Flash | Static RAM | Flash headroom |
|---|---:|---:|---:|---:|
| Release | 6816 | 6816 | 278 | 1376 |
| Debug | 8292 | 8169 | 282 | 23 |

`cmake --preset firmware-debug && cmake --build --preset firmware-debug &&
python3 tools/check_stm8l_uart.py --build-dir build/firmware-debug`: PASS.
ANA-003 evidence: build/evidence/ana-003-20261201T160345Z-004622eb/summary.json.
Generated UART checks retain divisor 139, BRR2-before-BRR1 ordering, bounded
polling, SR-before-DR error handling, PC5/PC6 setup and preserved factory trim.
That firmware build is the existing scaffold, not completed sensor composition.

This supersedes the partial-probe Flash failure below, not final-image acceptance.
Only 23 Debug bytes remain before SPI/sleep/final composition/diagnostic work;
further increments must pass the same resource gate. Task 4.3 remains partial,
progress remains 11/32, and measured stack, physical UART/RF/timing and complete
sensor operation remain unverified. No hardware access or flashing occurred.

## Radio size optimization: 2026-12-01

Owner-requested radio-only optimization retains all protocol behavior, 32-bit
timestamps, exact deadline boundaries and non-renewable recovery. src/app/radio.c
now uses a constant opcode/length table, one next-command dispatch after transfer
completion and one failure exit in radio_poll. The table saves 69 Flash bytes,
shared transfer dispatch saves 63 and shared failure cleanup saves 53: 185 bytes
per profile in total. Moving control fields before buffers saved nothing;
switch-based phase dispatch added six bytes. Both experiments were discarded.
The public struct layout, probe, vendor code and compiler settings are unchanged.

`cmake --build --preset host --target radio_tests && ctest --test-dir build/host
-R '^UT-012$' --output-on-failure --no-tests=error --verbose --output-log
/workspace/build/evidence/window-radio-optimized-ut012.log`: PASS, 13 cases.
Every SPI opcode now has a length assertion, read dummy bytes are checked for
zero, and PA readback failure/recovery has an explicit regression. Existing
configuration, immutable FIFO, stale/missing GDO, unstable status, underflow,
wrap, 9/10/11 ms, exact 300 ms confirmation and nested cleanup checks still pass.

`cmake --build --preset host && ctest --test-dir build/host --output-on-failure
--no-tests=error --output-log /workspace/build/evidence/window-radio-optimized-host.log`:
PASS, all 21 native entries (13 unit, 8 integration).

`python3 tools/check_sensor_resources.py`: FAIL (exit 1), retained at
build/evidence/sensor-resources-8cce457a-4202-4ddb-b085-a7a086fb4c6d/summary.json.
Both profiles compile/link; Release map/image and board/event inspections pass.
Debug board inspection passes before the image checker rejects address 0xA000.

| ADC-inclusive partial probe | Before Flash | After Flash | Static RAM | Outcome |
|---|---:|---:|---:|---|
| Release | 7001 | 6816 | 278 | Map/image bounds PASS |
| Debug | 8477 | 8292 | 282 | FAIL: 100 bytes over 8192 |

This supersedes the size measurements immediately below, not the resource gate
or ADC draft limitations. SPI/sleep/final composition/diagnostics still remain;
the partial probe is not executable sensor firmware and must not be flashed.
No target execution, physical timing, RF qualification or measured stack safety
is claimed. Further adapter implementation remains blocked by Flash capacity;
task 4.3 stays unchecked and OpenSpec progress remains 11/32. The editor still
reports the pre-existing stdbool.h configuration-provider issue; GCC/SDCC
compilation succeeds and the resource failure is a real Flash overflow.

## ADC resource-review pause: 2026-12-01

Task 4.3 remains unchecked. A draft src/platform/stm8/sensor_battery.c now
replaces the battery stub in the excluded link probe. It compiles with SDCC
and uses single 12-bit VREFINT conversion, ADC clock divide-by-two, fast-group
192-cycle sampling and a four-tick startup delay within the non-renewable
10 ms measurement budget. It rejects active/LED-on/CSn-low starts, invalid
samples and expiry, and disables ADC/reference/clock on cleanup. CSn high
alone does not prove radio sleep: full composition must enforce that precondition.
DS9178 Rev4 pp79..80 gives up to 3 ms reference startup, 10 us buffer startup
and sampling, and an 8 MHz ADC limit at low supply. Vendor channel/buffer
selection was read; complete RM0031 routing analysis, adapter fault/ordering
tests and physical accuracy checks are still pending. This is a draft, not
completed ADC implementation or target qualification.

Executed `python3 tools/check_sensor_resources.py`: FAIL (exit 1), retained at
build/evidence/sensor-resources-31a282d4-35cf-4409-8538-1297b72dc694/summary.json.
Both profiles compiled/linked, but Debug extends past 0x9FFF and the image
checker rejects address 0xA000. Existing board/vector inspection passes for
Release and board setup inspection passes for Debug before the image rejection.

| Probe with ADC draft | Flash bytes | Static RAM | Outcome |
|---|---:|---:|---|
| Release | 7001 | 278 | Map/image bounds PASS |
| Debug | 8477 | 282 | FAIL: 285 bytes over the 8192-byte Flash budget |

Release SHA256 0da21aca1f1e7c17815785452fb7644e42e544f4701eb4a5a94bd0cb4b4cc1b1;
Debug SHA256 468d8504e454a2b42b306de9215ed3e99138bd6c9def183b898d580b94313ce8.
Neither is a complete sensor firmware image. SPI transfers, final sleep/main
composition and diagnostics still add code; removing fixture overhead alone
has not been shown sufficient. RAM is within bounds, but measured stack safety
is unverified. Do not flash either probe, especially the oversized Debug image.

Implementation paused at the required resource/design gate. Recommend a focused
size review of probe overhead and portable implementation before further adapter
work, preserving all behavior, vendor provenance and identical profile flags.
No feature removal, compiler-policy change, driver rewrite or board change is
authorized by this result. Tasks 4.1/4.2 are complete; 4.3 and subsequent tasks
remain open (overall 11/32). No hardware access or flashing occurred. Editor
stdbool.h/intrinsics.h warnings are configuration-provider issues; the recorded
gate failure is the real Flash overflow, not those diagnostics.

## EXTI and active-work tick: 2026-12-01

Task 4.2 / SWR-019/020/029: sensor_events.c implements PB1 GDO and PA2/PA3
both-edge ISRs, TIM4 1 ms active-work tick, atomic snapshots/contact rearm and
the clock/timer wake hook. DS9178 Rev4 pp40..41 confirms IRQ9/10/11/25;
RM0031 pp91/103 documents HSI and fast-wake HSI/8 behavior. Wake explicitly
restores HSI/div1 before starting TIM4 (128 prescaler, ARR124).

`cmake --preset firmware && cmake --build --preset firmware --target
window_sensor_link_probe`: PASS after correcting an initial EXTI_SelectPort
signature mismatch to EXTI_SetHalfPortSelection(PB low half, DISABLE).
`python3 tools/check_sensor_resources.py`: PASS with complete board/event
inspection at build/evidence/sensor-resources-f3ab0d49-42d5-401b-8c6e-8ddf48bd5f12/summary.json.
The preceding size-only event probe is retained at
build/evidence/sensor-resources-315ca75c-6ebc-4d02-89d8-2195e91133d4/summary.json.
Both images link actual INT entries at 0x802C/0x8030/0x8034/0x806C to the
corresponding ISR symbols. A corrupted GDO vector is rejected in each profile.
The gate checks iret returns, ISR call lists, save/SIM/restore sequences,
23-byte protected copies, both-edge settings and timer setup. Manual generated
instruction inspection confirms carry propagation through all four tick bytes.

Probe sizes: Release 6487 Flash / 298 static RAM; Debug 7963 / 302 bytes.
Release SHA256 f4cfe66664f6e44d37d3ff64b3bd54f435795e6d620173ed430ecfa78aebcdfb;
Debug SHA256 0f520e3a49159dab6deac46a0ec28c034ac35b66fe6850b769a23c2fd85029eb.
Debug partial-probe headroom is now only 229 bytes. Future work must retain
the resource gate; these sizes do not establish final-image fit.

`cmake --build --preset host && ctest --test-dir build/host -R
'^(UT-006|UT-007|UT-008|UT-012|IT-013-contracts)$' --output-on-failure
--no-tests=error --output-log /workspace/build/evidence/window-events-host-$(date -u +%Y%m%dT%H%M%SZ).log`:
PASS, five entries, including portable wrap/boundary/lifecycle checks. This
log is build/evidence/window-events-host-20261201T150957Z.log and does not execute
target ISRs. No hardware access or flashing occurred. Physical
wake, pulse timing, measured stack high-water and final check-and-sleep
composition remain NOT RUN; task 4.5 remains pending.

## Board GPIO and SPI setup: 2026-12-01

Task 4.1 / SWR-018/026: src/platform/stm8/sensor_board.c uses selected-device
ST APIs for GPIO, HSI/16 MHz, unremapped SPI1 mode 0/MSB/software NSS at nominal
1 MHz, LED, CSn, SO and reset-pin ownership. The owner confirmed PC5/PC6 are
unconnected in production: Release drives those two pins low as slow push-pull
outputs and disables the USART1 clock. Debug leaves them to its UART adapter.
Do not connect a UART adapter/external driver while using the production pin
configuration. Grounded inputs have no pull-up or interrupt; PA0/PA1 are never
modified. Only PA3 receives an input pull-up; PA2 retains external bias.

Executed `cmake --preset firmware && cmake --build --preset firmware --target
window_sensor_link_probe`: PASS. Executed `python3 tools/check_sensor_resources.py`:
PASS for both profiles, including tools/check_sensor_board.py generated-code
inspection of GPIO masks/modes/order, SPI arguments, remap and production UART
exclusion; seven unsafe-code negative checks rejected as expected. Vendor
GPIO_Init was inspected for ODR-before-DDR ordering. Ordinary vendor RTC/USART
compiler warnings remain; no new adapter compile error occurred.

Evidence: build/evidence/sensor-resources-abeff63b-1db9-482f-a927-36808db0cd2f/summary.json
contains source hashes, commands/logs, both maps and inspection outcomes.

| Probe | Flash | Static RAM | SHA256 |
|---|---:|---:|---|
| Release | 5572 | 274 | 0195b3d5342def3349827200648c969aed35c3b4e39d8a2dae3e3fc19ff2932c |
| Debug | 7048 | 278 | 6a4b25cd222bb0a224f8a910dbcb11e34751f23ff99cbd84ced9ff12ae533db9 |

This resolves the PC5/PC6 question from the preceding radio session, not overall
board/design approval. This adapter is linked into the excluded probe, not the
unfinished firmware composition. Probe images were not executed or flashed.
Interrupts, ADC, SPI transfers, sleep and final composition remain pending;
physical pin/SPI captures and stack high-water are NOT RUN. Debug partial-probe
headroom is 1144 bytes; future adapter additions must pass the same resource gate.

## Portable CC1101 protocol: 2026-12-01

Task 3.6 implements src/app/radio.c and include/app/radio.h for SWR-026/027/032.
It performs asynchronous reset, full configuration/readback, full FIFO before
STX, transaction-associated GDO completion, stable MARCSTATE/TXBYTES reads,
normal sleep and non-renewable fault recovery without automatic retransmission.
tests/radio-configuration.md records the complete table, source references,
derived RF values, errata treatment and physical-evidence limits. The platform
contract now includes reset-pin ownership; only host/link-probe implementations
exist. This is not a target adapter or completed sensor firmware.

Executed commands:

- `cmake --preset host && cmake --build --preset host --target radio_tests &&
	ctest --test-dir build/host -R '^UT-012$' --output-on-failure --no-tests=error`:
	PASS. Final UT-012 contains twelve cases: reset/config/readback, ready and SPI
	9/10/11 ms, immutable FIFO/STX order, stale/missing GDO, unstable status and
	underflow, recovery/no replay, 99/100/101 ms total cleanup, bad readback,
	tick wrap/late completion, nested SPI failure, complete 42-byte-transfer
	timeout and confirmation exactly at the 300 ms TX deadline.
- `cmake --preset firmware && cmake --build --preset firmware --target sensor_core`:
	PASS, SDCC compilation. Final code was also cross-built by the probe below.
- `cmake --build --preset host && ctest --test-dir build/host
	--output-on-failure --no-tests=error --output-log
	/workspace/build/evidence/window-radio-host-20261201T143920Z.log`:
	PASS, all 21 entries (13 unit, 8 integration), including discovery and
	controlled failure propagation. The log contains all twelve UT-012 case names.
- `python3 tools/check_sensor_resources.py`: PASS, including mandatory
	radio_init/radio_poll/radio_start symbols in both maps. Final evidence:
	build/evidence/sensor-resources-d2aad37a-f47f-42dc-9fbf-cd7d1bad20db/summary.json.
	Initial radio-inclusive probe also passed at
	build/evidence/sensor-resources-fdd6c12f-45d7-4431-96f4-321e19c32a99/summary.json.

| Probe | Flash bytes | Static RAM bytes | SHA256 |
|---|---:|---:|---|
| Release | 4862 | 275 | d3f975aa83710ea24a443511f8153f2bc3c4dc44f618a6ab7ef07da48906ffc9 |
| Debug | 6713 | 279 | 79918509c2ef6c16a9ac7bea84dc605ef78de93ae419b214eda081ed6589ffcd |

Debug probe headroom is 1479 Flash bytes. Real adapters, vectors, final
composition and diagnostics remain outstanding; probe fit is not final-image
fit. Static data remains below 0x0300 and the upper 256-byte stack reservation
is retained; measured stack high-water is NOT RUN. Never flash these probes.

The first protocol extension compile found an obsolete trailing code block;
it was removed and the same compile passed. Datasheet inspection also corrected
the initial configuration write to skip FSTEST/AGCTEST and restore sleep-volatile
test registers on wake before the final test/probe results above. Editor-only
stdbool.h resolution warnings from the SDCC configuration provider remain;
GCC and SDCC actual compiles pass. pypdf 7.2.0 was installed only in .venv to
read the supplied hardware PDFs; it is not a build or test dependency.

No target access or flashing occurred. Full IT-013 composition, real IT-014
adapters, board-level ANA-005 review, all physical SVTs and RF power acceptance
remain unverified. Next task 4.1 depends on task 1.4 board review: production
PC5/PC6 external connections/bias must be confirmed before selecting their
low-power configuration. RF output-power tolerance remains open under R3.

## Function-level driver linkage: 2026-12-01

The owner approved linking only needed driver functions after the resource
review below. CMake now uses tools/archive_stm8.py for the required ADC, CLK,
EXTI, GPIO, ITC, SPI, SYSCFG, TIM4 and USART modules. It separates generated
assembly functions and shared constants into archive members, verifies exported
definitions and CODE/CONST size totals, and rejects unsupported layouts.
Vendor sources, compiler settings and behavior are unchanged. Other modules and
special RAM routines retain their original boundaries. Both profiles use this
policy; all 22 applicable modules still compile and all 399 APIs remain available.

Executed checks:

- IT-011: `python3 tools/check_stm8l_drivers.py --build-dir
	build/evidence/sensor-resources-aab99358-cf74-45d2-bbbf-ac76de3eddd9/firmware`
	PASS, including provenance, all 399 definitions, both header orders, CPU
	entry instructions and missing-ADC_Init negative. The gate also executes
	tests/integration/test_stm8_archive.py: three tests PASS for selective and
	transitive ITC linkage, unchanged 3-byte CPUCC sequence, all ITC APIs,
	repeat archiving, reference-selected CLK constants and rejected RAM layouts.
	Evidence: build/evidence/it-011-20261201T140608Z-26f01b7f/summary.json
	and selective-archive.log in that directory.
- IT-012: `python3 tools/check_stm8l_ram.py --build-dir
	build/evidence/sensor-resources-aab99358-cf74-45d2-bbbf-ac76de3eddd9/firmware`
	PASS for RAM load/run/copy and both negative fixtures.
	Evidence: build/evidence/it-012-20261201T140515Z-89fa5241/summary.json.
- IT-001/002 and build portion of IT-015: `python3 tools/check_builds.py`
	PASS for fresh builds in both profile orders, identical profile policies,
	incremental builds and host SDCC isolation; all 20 native CTest entries PASS.
	Evidence: build/evidence/builds-dbcf8021-5874-4555-b2b8-31d30a7e3e4f/summary.json.
- Incremental resource check: `python3 tools/check_sensor_resources.py` PASS.
	Evidence: build/evidence/sensor-resources-aab99358-cf74-45d2-bbbf-ac76de3eddd9/summary.json.
- After correcting CMake's static-library script dependency to SOURCE
	OBJECT_DEPENDS, the same resource command passed again with identical image
	hashes: build/evidence/sensor-resources-9b86c588-3938-4147-bd65-f11a95473b2c/summary.json.
	`ninja -C build/evidence/sensor-resources-9b86c588-3938-4147-bd65-f11a95473b2c/firmware
	-t query CMakeFiles/stm8l_drivers.dir/third_party/stm8l/src/stm8l15x_itc.c.rel`
	confirmed tools/archive_stm8.py as an implicit object dependency.
- `openspec validate add-window-sensor --strict`: PASS after recording the
	owner-approved archive-granularity decision.

| Probe profile | Previous Flash | Current Flash | Saved | Static RAM |
|---|---:|---:|---:|---:|
| Release | 5903 | 2780 | 3123 | 144 |
| Debug | 8111 | 4631 | 3480 | 148 |

All sizes are bytes; Flash budget remains 8192. Debug probe headroom is now
3561 bytes. Maps and image hashes are in the resource summary. This resolves
the immediate whole-driver linkage concern, not final sensor fit: the probe
has fixture overhead and lacks the real radio/adapters/diagnostics. Stack
high-water, hardware validation and all unfinished sensor tasks remain unverified.
No target access or flashing occurred. OpenSpec progress remains 8/32.

The initial focused test failures (missing configuration include path and
tab-separated directives) were corrected before integration. The first
two-profile attempt rejected ADC's `.byte` directive; that failed run remains
at build/evidence/sensor-resources-c17d3b99-9a8b-4c63-b204-8ed98fb60ecb/summary.json.
The succeeding run above includes explicit support for that SDCC directive.
The earlier whole-object pause below is historical and superseded by this
owner-authorized linkage adjustment; no features or APIs were removed.

## Window sensor lifecycle: 2026-12-01

Task 3.5 is implemented in src/app/sensor.c with its public contract in
include/app/sensor.h and include/app/README.md. Radio completion is injected
only after local completion or bounded cleanup; the CC1101 implementation is
not present. The lifecycle services startup, independent LED completion,
debounce/gesture selection, fresh ADC sequencing, immutable packet encoding,
zero-queue discard and atomic platform rearm. Same-cycle button commands win
with the newly accepted reed state, without a second packet or later replay.

Executed commands and evidence:

- `cmake --preset host && cmake --build --preset host`: PASS, native C99.
- `ctest --test-dir build/host -R '^UT-008$' --output-on-failure --no-tests=error
	--output-log /workspace/build/evidence/window-sensor-lifecycle-20261201-ordering.log`:
	PASS, nine lifecycle cases. Includes all six button-command/reed-direction
	combinations, unfinished gestures, startup-held and busy-held release,
	action ordering, unchanged active packet, no replay, independent LED/TX
	ordering, ADC 9/10/11 ms and invalid sample, wrap and sleep/rearm injections.
- `ctest --test-dir build/host --output-on-failure --no-tests=error --output-log
	/workspace/build/evidence/window-sensor-lifecycle-20261201-regression.log`:
	PASS, all 20 current CTest entries (12 unit, 8 integration).
- `python3 tools/check_sensor_resources.py`: PASS for the incremental link
	probe. Raw build logs, source/image hashes and maps:
	build/evidence/sensor-resources-1470155f-e64a-45f0-8f19-d6078fd5f4f6/summary.json.
	Release 5903 Flash/144 static RAM bytes; Debug 8111 Flash/148 static RAM
	bytes. Static RAM is below 0x0300 and the upper 256-byte stack reservation
	is intact. Stack high-water is unmeasured. The platform probe uses link-only
	stubs, not real ADC/GPIO/sleep adapters, and must never be flashed.

The earlier arbitration pause below is resolved by the owner's button-first
decision and its approved planning update. Work now pauses for resource design
review: Debug has only 81 of 8192 Flash bytes left in this probe before radio,
real target adapters and diagnostics. The probe passes; no actual overflow or
complete-image fit is claimed. No vendor rewrite, build-policy change, feature
removal or profile exception has been made to force a fit.

UT-008 is not full IT-013 radio composition or IT-014 target atomicity proof.
No target access, flashing, RF/ADC measurement or new SVT result occurred.
The SDCC-only probe still has the known editor configuration-provider header
diagnostic; both real cross-link checks passed.

## Window sensor profile foundation: 2026-12-01

Task 2.1 only: firmware is Release, firmware-debug is Debug. Both use identical
compiler/linker policy; UART and smoke dependencies link only in Debug.
Release currently contains an inert entry-point scaffold (43 Flash bytes, zero
static RAM); it is NOT a working sensor image and MUST NOT be flashed. Debug
retains the existing 3419-byte UART image (6 static RAM). Sensor composition,
profile-aware serial preflight and hardware acceptance remain pending.

- `cmake --preset firmware && cmake --build --preset firmware && cmake --preset firmware-debug && cmake --build --preset firmware-debug`: PASS.
- `python3 tools/check_profiles.py`: PASS for compiler policy, UART selection,
	map bounds and intentional compiler-flag mismatch rejection.
- `python3 tools/check_builds.py`: PASS for IT-001/002 and the build portion of
	IT-015, both profile orders, native SDCC sentinel and existing host regressions.
	Raw commands, logs, source/image hashes and profile data:
	build/evidence/builds-1a1a0288-bab0-426e-b06d-e4855dd3c746/summary.json.
- `cmake --build --preset firmware --target check_stm8l_drivers`: IT-011 PASS,
	22 modules/399 definitions, provenance and missing-definition negative.
	Evidence: build/evidence/it-011-20261201T130728Z-f448685c/summary.json.

No target access, flashing, power measurement or new SVT result occurred.
Historical results below apply only to their identified images.

### Sensor platform contracts

Task 2.2: include/platform/sensor.h defines standard-C inputs/time, UID,
battery, LED, SPI and sleep contracts. tests/support/fake_sensor.c implements
link-time fakes with timestamped action traces and sleep/rearm edge injection.
INS-001 boundary inspection: only stdbool.h/stdint.h are included by the public
header; no ST types, MMIO or ISR syntax. Target implementation is still pending.

`cmake --preset host && cmake --build --preset host` passed with native C99
warnings as errors. `ctest --test-dir build/host -R '^IT-013-contracts$'
--output-on-failure --no-tests=error --output-log
/workspace/build/evidence/window-sensor-contracts-20261201.log` passed all four
contract cases. IT-013 full sensor composition and IT-014 target atomicity are
NOT RUN; these fake checks do not substitute for either. IT-003-discovery also
passed, including controlled failures, with output retained in
build/evidence/window-sensor-discovery-20261201.log.

### Early sensor resource gate

Task 2.3: `python3 tools/check_sensor_resources.py` passed the early IT-014
link-only resource gate, retaining exact commands, maps and hashes in
build/evidence/sensor-resources-a71cfa79-bc1d-4446-96df-d42686b094ac/summary.json.
Required ADC/SPI/TIM4/EXTI/GPIO/CLK/ITC symbols and Debug UART/smoke symbols
were present. Release uses 3733 Flash/25 static RAM bytes; Debug uses
5941 Flash/29 static RAM bytes. All static allocations are below 0x0300;
0x0300..0x03FF remains reserved for stack. Stack high-water is NOT measured.
This is a dependency lower bound, not a complete sensor resource PASS. Debug
has only 2251 Flash bytes left for portable logic and target adapters.
The excluded window_sensor_link_probe target is NEVER a flashable test image.

### UID identity implementation

Task 3.1: src/app/identity.c computes bitwise CRC-32/ISO-HDLC; src/main.c
initializes the volatile RAM identity once at boot. src/platform/stm8/uid.c
reads only indices 0..11 from owner-provided base 0x4865; no programming path.
UT-009 and UT-009-oracle PASS: standard vector, incremental agreement, exact
12-byte read count/order and 18 independent binascii.crc32 vectors (including
every UID-byte mutation). Adjacent fake state does not affect the hash.
Commands: native configure/build and `ctest --test-dir build/host -R
'^(UT-009|IT-013-contracts)' --output-on-failure --no-tests=error --output-log
/workspace/build/evidence/window-sensor-identity-order-20261201.log`.

Both firmware profiles and tools/check_profiles.py passed. INS-008/IT-014 UID
assembly inspection: uid.c.asm checks `cp a, #0x0c`, adds `#0x4865`, reads
`ld a, (x)` and writes only the caller's result pointer. Extent ends at 0x4870;
no UID/NVM store or unlock call. This is static inspection, not factory-address
or hardware validation. SDCC-only probe editor header diagnostics are the known
configuration-provider issue; actual SDCC builds pass.

Updated driver-plus-identity gate: `python3 tools/check_sensor_resources.py`
PASS; Release 3997 Flash/29 RAM, Debug 6205 Flash/33 RAM, stack reserved but
unmeasured. Evidence: build/evidence/sensor-resources-7683ea7f-fefb-4700-8def-0401887a850f/summary.json.
Full sensor composition is still pending; neither image is qualified to flash.

### Packet and battery arithmetic

Task 3.2: src/app/packet.c validates all fields before modifying its five-byte
output, encodes the ID big-endian and uses 32-bit millivolt conversion and
clamped nearest/upward-tie quantization. UT-010/011 passed: 288 valid packet
vectors, invalid byte-value sweeps, output guards, 0..65536 mV quantization,
UINT32_MAX clamp and all 4095 valid ADC codes against a 64-bit host oracle.
Command: `ctest --test-dir build/host -R '^UT-01[01]$' --output-on-failure
--no-tests=error --output-log /workspace/build/evidence/window-sensor-packet-battery-20261201.log`
after native configure/build. No physical ADC accuracy is inferred.

`python3 tools/check_sensor_resources.py` passed with these functions linked:
Release 4249 Flash/38 static RAM; Debug 6457 Flash/42 static RAM. Evidence:
build/evidence/sensor-resources-0eafe509-dd6c-422f-9868-ad6677b1e849/summary.json.
The probe remains a lower bound with no sensor state machine or target sampling.

### Independent input debounce

Task 3.3: src/app/inputs.c provides independent 20 ms generation-aware
debounce. UT-006 PASS (four cases): both edges at 19/20/21 ms, bounced edges
returning to the sampled level, independent/simultaneous inputs, tick and
generation wrap. Command: `ctest --test-dir build/host -R '^UT-006$'
--output-on-failure --no-tests=error --output-log
/workspace/build/evidence/window-sensor-debounce-20261201.log` after native
configure/build. Target resource gate PASS: Release 4637 Flash/64 static RAM,
Debug 6845 Flash/68 static RAM. Evidence:
build/evidence/sensor-resources-5f07d89b-e708-4e7d-9c2a-211f7b54b1ff/summary.json.
Only 1347 Debug Flash bytes remain; target input capture and physical timing
are not implemented or verified by these portable tests.

### Exclusive button gestures

Task 3.4: src/app/inputs.c recognizes single/double/long gestures from accepted
edges. UT-006/007 PASS after native configure/build. Five UT-007 cases cover
399/400/401 ms second presses, first/second 1999/2000/2001 ms holds/releases,
exclusive commands, held-button release-before-rearm, fresh subsequent presses,
tick wrap and delayed polling of an accepted boundary edge. Evidence:
build/evidence/window-sensor-gestures-20261201.log from `ctest --test-dir
build/host -R '^UT-00[67]$' --output-on-failure --no-tests=error --output-log
/workspace/build/evidence/window-sensor-gestures-20261201.log`.
Busy-time discard still requires sensor composition (task 3.5), not this test.

Resource gate PASS: Release 5092 Flash/69 static RAM, Debug 7300 Flash/73 static
RAM. Evidence: build/evidence/sensor-resources-cecae08c-aade-4750-8b5f-c57ec19bf608/summary.json.
Only 892 Debug Flash bytes remain before lifecycle/radio/target adapters; this
is a fit risk, not proof the complete image fits or already overflows.

Implementation paused before task 3.5 for an unspecified arbitration rule:
simultaneously eligible idle-time reed transition and button command, with
zero queue capacity. No priority, buffering exception or dropped-event policy
has been silently introduced. Startup/busy lifecycle remains unimplemented.

Final current-slice regression: `python3 tools/check_builds.py` PASS with new
evidence in build/evidence/builds-de7f7bc0-15c7-45e1-98a7-d2892301eb44/summary.json.
It configured/built both firmware profiles in both orders and ran the complete
current native suite with the SDCC sentinel, while comparing profile compiler
policy, UART linkage and memory bounds. `openspec validate add-window-sensor
--strict` PASS. No target access or new hardware evidence was produced.

## Driver integration and real UART PASS: 2026-11-30

Current image SHA256:
adc8b017f286357acba5af766d873984c89d41233d16fa71e7317b07de0400b1.
SDCC4.2.0 #13081, medium model, STM8L05X_LD_VL.3419 Flash bytes,6 static
RAM bytes, no production RAM-code/load reservation, SP0x03ff. Root CMake was
reread after reported edits; configure/build returned zero with no work and
the same image hash. Resource/call-depth analysis is in cmake/target-memory.md.

| Case | Current result | Evidence under build/evidence/ |
|---|---|---|
| UT-001..005 | PASS,5 CTest entries | unit-20261130.log;UT-005 production helper also in ut-005-20261130.log |
| IT-003..008, IT-010 | PASS,7 CTest entries | integration-20261130.log;portable UART boundaries in uart-boundaries-20261130.log |
| IT-001 | PASS | stm8l-final-clean-20261130.log and builds-1124fd40-9ee1-4715-976f-82a1e2db3b0c/summary.json |
| IT-002 | PASS | Same builds summary, sentinel_invocations0, exact native source/dependency checks |
| IT-011 | PASS | it-011-20261130T114643Z-4ab9ff4f/summary.json;22 modules/399 APIs,header/CPU checks,I2C vectors,missing-definition negative |
| IT-012, ANA-002 | PASS,static only | it-012-20261130T114643Z-1b53be8f/summary.json;RAM load/run/copy,reviewed instructions,two real linked negatives |
| ANA-001 | PASS,static only | cmake/target-memory.md;ANA-003 retained image/map |
| INS-005, INS-006 | PASS | Final vendor reproduction and cited device inventory recorded in change implementation-review.md |
| INS-007, ANA-003 | PASS | ana-003-20261130T114644Z-c241b8d7/summary.json and change uart-review.md |
| SVT-001 | PASS,real | svt-001-20261130-migrated-a7e4132c/summary.json and uart.jsonl;adjacent preflight/flash logs |
| INS-003 | PASS | traceability.md and change test-plan.md;strict OpenSpec and structured evidence checks |

Hardware authorization was explicit. User confirmed3.3 V target/UART levels,
PC5 to adapter RX,PC6 from adapter TX,common GND,correct SWIM wiring and closed
monitors. FT232R0403:6001 serialBG03ENXV was available at/dev/ttyUSB0;
ST-Link V2 USB0483:3748 was present. No visible process fd held the UART;
runner uses exclusive=True. These are user-confirmed electrical conditions,
not voltage measurements by the assistant.

`bash tools/flash.sh build/firmware/firmware.ihx` first failed to open USB in
the sandbox, before any reported write. The explicitly authorized outside-sandbox
retry exited0 and reported3419 bytes written at0x8000. Both logs are retained
as svt-001-20261130-migrated-a7e4132c-flash.log and -flash-retry.log. The user
then confirmed board reset and monitors closed. Only production firmware was
programmed; no RAM fixture or Flash-write API exercise occurred.

The exact runner command is in summary.json: real mode,115200 8-N-1,no flow
control,/dev/ttyUSB0,timeout5,matching firmware ID. One TX request
RUN:SVT-001\n was followed by fragmented RX that joins to TEST:SVT-001:PASS\n.
Run time2026-11-30T11:59:02.587581Z to11:59:02.610233Z, elapsed
0.022647320000032778 seconds,exit0. No serial retry was performed. This is
fresh migrated-image evidence, not the older November27 PASS.

Earlier patch/harness/isolation failures remain in their evidence directories
and are explained in the change implementation-review.md and ram-execution.md.
The old NOT RUN hardware status is superseded only for this verified image.
Stack high-water,physical Flash operations,other peripheral behavior,voltage
measurements and timing/power margins remain unmeasured. The C/C++ editor's
intrinsics.h diagnostic is a configurationProvider issue;actual SDCC builds
pass. Historical foundation sections below retain their original dates/scope.

Final INS-003 found the earlier relative CTest --output-log paths had not
created logs at their documented locations. All5 unit and7 integration cases,
plus focused UT-005 and UT-004/IT-010, were rerun successfully with absolute
/workspace/build/evidence/ paths. The named logs now contain these fresh PASS
results. No firmware or hardware rerun was required. Structured checks verify
all final target summaries,zero sentinel calls,16 active requirement rows,and
the real response/flash/current-image identity. Strict OpenSpec validation passes.

## Scope removal - 2026-11-29

The user withdrew SWR-010 and IT-009 after removing task 4.4, and also requested
removal of the dependency-pin regression. Both IDs remain reserved and must not
be reused. Fresh-container/offline/editor validation is no longer an acceptance
gate for this change. No execution or PASS is claimed for that withdrawn case.
Existing commands, editor tasks and dependency pins remain implemented; INS-004
is retained as supplementary inspection evidence. All 25 tracked tasks remain
complete. Earlier statements below that these IDs remain active or incomplete
describe the scope at the time and are preserved as historical evidence.

Removal checks on 2026-11-29: `openspec validate stm8-project-foundation --strict`
passed. A Node assertion check confirmed ten active requirements and 19 retained
cases mapped, with neither retired ID in active task references or table rows.
`cmake --preset host` passed; JSON CTest discovery contained 11 tests and no
dependency-pin regression. `cmake --build --preset host` passed (no work), then
`ctest --test-dir build/host -R '^IT-003-discovery$' --output-on-failure --no-tests=error --output-log build/host/scope-removal-discovery.log`
passed, exit 0. This focused check covers suite selection and controlled failure
propagation after removal; it is not a new full-regression or hardware run.

## Task 4.4 prerequisite recheck - 2026-11-29

IT-009 remains NOT RUN. In the current development container,
`command -v docker`, `command -v podman`, and `command -v devcontainer`
returned no executable paths. Socket checks with `test -S` found neither
`/var/run/docker.sock` nor `/run/podman/podman.sock`. No fresh container was
created, and no fresh dependency setup, offline repetition or editor-task
verification was executed during this recheck.

Task 4.4 explicitly requires fresh-environment evidence and must remain
unchecked when fresh-container tooling is unavailable. Existing-container
build/test results are not a substitute. Resume from a host with a working
container runtime: create a disposable fresh workspace/container from the
documented configuration, record setup, run firmware/host builds and both
host suites, repeat with networking disabled after setup, check missing-target
NOT RUN behavior, and exercise the non-hardware editor tasks. Preserve the
commands, exits, environment identity and network-isolation evidence. Do not
delete the existing workspace or its hardware evidence to create this fixture.

Progress remains 25/26 tasks complete; SWR-010's full IT-009 acceptance is open.

## Task 5.4 evidence review - 2026-11-29

SVT-001 passed on actual hardware on 2026-11-27 at 14:53:37 UTC. This
review reconciles retained evidence; no new flash, reset or serial operation
was performed on 2026-11-29. The older FAIL and NOT RUN outcomes below remain
historical evidence, not the current SVT result.

- Run: `build/evidence/svt-001-20261127T145309Z-82ef4ca7-retry/`.
	`summary.json` records real mode, started=true, PASS, exit 0, and
	0.018899650 seconds elapsed against a five-second deadline (six-second
	completion bound). It maps SWR-006, SWR-009 and SWR-011.
- `uart.jsonl` records one `RUN:SVT-001\n` transmission and the fragmented
	response `TEST:SVT-001:PASS\n`, received after transmission and before the
	deadline. The summary retains the exact runner command and environment.
- Serial configuration: `/dev/ttyUSB0`, 115200 baud, 8-N-1, no flow control.
	Target configuration: STM8L051F3P6, internal HSI, PC5 TX / PC6 RX and ST-Link
	V2, as documented in the target procedure. No voltage, runtime stack, timing
	margin or power measurement is inferred from this smoke-test result.
- Image SHA256:
	`1ed55dc3c4a9b394ecff543811123a61d893fe323ae4a5d7204ae81d04da8980`.
	The adjacent `svt-001-20261127T145309Z-82ef4ca7-firmware.sha256` matches
	both the run's firmware ID and the current `build/firmware/firmware.ihx`.
	`svt-001-20261127T145309Z-82ef4ca7-flash.log` records ST-Link programming
	of that image path: 692 bytes at 0x8000, OK, Bytes written: 692. The earlier
	November 23 read-back/reset logs belong to a different image and are not
	reused as proof of read-back/reset for this run.
- Build evidence: `build/evidence/builds-69a4711d-31aa-4de2-b243-e71f4abce0e5/summary.json`
	records PASS, the same image checksum, source checksums, 692 Flash bytes,
	six static RAM bytes and zero host SDCC sentinel invocations.
- Prior November 27 attempts are preserved: `svt-001-20261127T144626Z-3937d3f4/`
	timed out (FAIL, exit 1); `svt-001-20261127T145309Z-82ef4ca7/` could not
	exclusively lock the serial port (NOT RUN, exit 2, no request sent).
	The successful retry is a separate invocation, not an automatic retry.

This evidence closes task 5.4's real-target smoke execution and evidence scope.
Task 4.4 (IT-009, fresh-container/offline/editor workflow) remains incomplete.
The protocol's cross-invocation correlation limitation and unmeasured physical
properties remain as documented; this is not validation of all peripherals.

## Real target attempt - 2026-11-23 12:56 UTC

The user explicitly requested compile, flash and serial capture. Firmware
configure/build and image/map checks passed: 672 Flash bytes, six static RAM
bytes, SHA256 f61c7dca4754dea20e0895523360c899fca98e05e078ee6059ff514f1a025005.
`bash tools/flash.sh build/firmware/firmware.ihx` programmed 672 bytes through
ST-Link V2. `stm8flash -c stlinkv2 -p stm8l051f3 -s flash -v build/firmware/firmware.ihx`
verified all 672 image bytes. A subsequent `stm8flash ... -R` reset the board.
Logs: `build/evidence/hardware-20261123/{flash,verify,reset}.log`.

The host kernel exposed the FT232 as ttyUSB0, device 188:0, but its container
node was missing. With authorized unsandboxed access, `/dev/ttyUSB0` was created
as character device 188:0, mode 660. This runtime workaround is not persistent
container configuration. `.venv` was created without ensurepip; system pip's
`--python .venv/bin/python` installed pinned pyserial 3.5 locally.

The real runner opened `/dev/ttyUSB0` at 115200 8-N-1, no flow control, and sent
one `RUN:SVT-001\n`. It received exactly two NUL bytes (`00 00`), then returned
exit 1, FAIL: Timeout awaiting response, elapsed 5.012431 seconds. No matching
response was received and no automatic retry was made. This is now a failed
executed SVT-001 attempt, not NOT RUN or PASS. No firmware source was changed.

Exact command/configuration, timestamps, image identity and raw TX/RX are in
`build/evidence/hardware-20261123/svt-001/summary.json` and `uart.jsonl`.
The capture alone does not distinguish pin/wiring, electrical levels, clock/baud
or peripheral configuration faults. Physical TX/RX crossover, common ground,
safe voltage levels and measured UART timing remain diagnostic prerequisites.
The pre-flash statuses below are historical and superseded by this attempt;
successful target validation remains unresolved.

## Current UART extension - 2026-11-23

The user approved extending the original scope with PC5 TX, PC6 RX, internal
HSI and 115200 baud. The current firmware now supplies SVT-001; all no-UART
statements and 132-byte/3-byte metrics in the historical sections below refer
to the pre-extension image, not the current build.

Implemented: target-only polling USART1 driver; portable constant-memory command
parser and service; real counter smoke check before PASS. Exact request is
`RUN:SVT-001` plus LF or CRLF. Invalid/overlong/error-affected lines cannot
trigger a result and discard through LF. Initialization and TX polling are
finite; failure stops main until reset with no automatic retry. No UART ISR,
DMA, heap, unsolicited PASS or peripheral library was added.

| Check | Command / evidence | Result |
|---|---|---|
| UT-004 | Native build; `ctest --test-dir build/host -R '^UT-004$' -V --no-tests=error --output-log build/host/uart-unit.log` | PASS, three Unity cases |
| IT-010 | `ctest --test-dir build/host -R '^(UT-004|IT-010)$' -V --no-tests=error --output-log build/host/uart-service.log` | PASS, real service/parser/counter with UART fake |
| Host regression | `cmake --preset host`; `cmake --build --preset host`; `ctest --test-dir build/host -V --no-tests=error --output-log build/host/uart-regression.log` | Exit 0; all 12 entries pass, four unit/eight integration |
| IT-001 / ANA-001 | Firmware configure/build; `python3 tools/check_firmware.py build/firmware/firmware.ihx --map build/firmware/firmware.map` | Exit 0; 672 Flash bytes, six static RAM bytes, stack budget preserved |
| IT-002 | `python3 tools/check_builds.py --output build/evidence/uart-build-isolation` | Exit 0; both orders, independent caches, zero SDCC sentinel invocations during host-only work |
| INS-002 / INS-003 | Updated target procedure, registry and traceability; strict OpenSpec validation and ID join | PASS for review; 11 requirements and 20 cases mapped |
| SVT-001 | Not invoked; nothing flashed or reset | NOT RUN |

Build identity: Intel HEX SHA256
`f61c7dca4754dea20e0895523360c899fca98e05e078ee6059ff514f1a025005`.
The current image and independent build-isolation image hashes match. Source
hashes, tool versions, commands/exits and maps are retained under
`build/evidence/uart-build-isolation/`. Tools remain SDCC 4.2.0, GCC 13.3.0,
CMake 3.28.3 and Python 3.12.3 in the existing Linux x64 container.

Register references and initialization review are in `src/platform/stm8/README.md`:
DS9178 Rev 4 and RM0031 Rev 15 verify addresses and remap bits. Generated
assembly writes BRR2 0x0B before BRR1 0x08, enables USART1 clock, and sets
SYSCFG_RMPCR1 bits 5:4 to 10. Divider-only error is -0.07994%; HSI tolerance
and real UART behavior remain unmeasured. `cmake/target-memory.md` records the
updated map and deeper nonrecursive smoke-test call chain. No measured stack,
timing, power or register-side-effect claim follows from compilation.

UT-004 initially failed because its boundary assertion assumed a ten-byte
command; RUN:SVT-001 is eleven bytes. The assertion now derives its bound from
the literal length, and the same check passed. No implementation failure was
hidden by weakening the malformed-input or memory-bound criteria.

Prerequisites: USB discovery detected ST-LINK/V2 (0483:3748) and FT232
(0403:6001); sysfs assigned ttyUSB0, but the last device-node inspection found
no UART node inside this container. User-confirmed pin/clock/baud settings are
recorded; electrical compatibility and flashed image identity are unverified.
An image built here is not evidence that the connected board runs it. No
firmware was flashed or UART opened. The user's terminal context records Unit
Tests exiting 0; full fresh-container/offline/editor acceptance remains open.

Current implementation status: 24/26 tasks complete once extension task 7.3 is
recorded. Tasks 4.4 and 5.4 remain incomplete. SWR-006/SWR-009/SWR-011 still need
real SVT evidence; SWR-010 still needs full fresh-environment evidence. Historical
status and reports below are preserved, not reclassified as current execution.

## 2026-11-23 initial implementation

Environment: Linux development container, SDCC 4.2.0 #13081, GCC 13.3.0,
CMake 3.28.3, Python 3.12.3. No target execution has occurred.

| Check | Command or procedure | Result | Evidence |
|---|---|---|---|
| Initial INS-001 (SWR-001) | Node check of eight ownership READMEs and build/venv/cache ignore patterns | PASS for initial layout only | Each expected file exists with meaningful content; final ownership inspection pending |
| C source compile check (SWR-002/004/005) | `gcc -std=c99 -Wall -Wextra -Werror -pedantic -Iinclude -fsyntax-only src/app/counter.c src/app/controller.c src/platform/stm8/output.c src/main.c` | PASS | Exit 0; no warnings |
| Initial IT-001 (SWR-002) | `cmake --preset firmware --fresh` then `cmake --build --preset firmware` | PASS for configure/link | `build/firmware/firmware.ihx`, `firmware.map`, generated main assembly; 132 Flash bytes, 3 static RAM bytes, SP=0x03FF |
| Initial native build (SWR-003) | `cmake --preset host` then `cmake --build --preset host` | PASS for configure/compile | `build/host/CMakeCache.txt` selects GCC; separate SDCC cache retained; complete IT-002 pending |

Initial firmware linking failed with a static application archive. Replacing
it with shared object-library inputs resolved the symbols. The first map placed
the synthetic SSEG marker after code; binding SSEG to 0x0300 resolved that
placement. Both fixes were followed by successful firmware rebuilds.

## Unit execution

`cmake --preset host && cmake --build --preset host` exited 0. Then
`ctest --test-dir build/host -L unit --repeat until-fail:2 -V --no-tests=error --output-log build/host/unit.log`
exited 0: UT-001, UT-002 and UT-003 each passed twice. The complete assertion
output is retained in `build/host/unit.log`; CMake cache and executables are in
`build/host/`. The same real portable C sources are compiled in strict C99 mode.
UT-001's two Unity assertions produced identical successful output both times.
Python exercised four parser cases and five deterministic deadline cases.

Initial build and host checks do not establish hardware behavior or measured
stack safety. Remaining case outcomes will be recorded separately below.

## Discovery and integration

`cmake --preset host` and
`ctest --test-dir build/host -R '^(IT-003-discovery|IT-004)$' -V --no-tests=error --output-log build/host/discovery.log`
passed (exit 0, two cases). The retained log includes nonempty disjoint suite
selections, real controller/counter/fake assertions, and disposable Unity
fixtures whose unit and integration assertions deliberately failed. Both nested
CTest invocations and the empty-label selection returned 8; the parent asserted
these failures. These expected failures are not default-suite regressions.

`ctest --test-dir build/host -R '^IT-00[5678]$' -V --no-tests=error --output-log build/host/runner.log`
passed (exit 0, four cases). The log retains simulated summaries, TX/RX bytes,
request ordering, and elapsed wall-clock measurements for 0.1-second attempts
(both below 1.1 seconds). PASS/FAIL/NOT RUN metadata, disconnect classification,
stale input, parser composition and evidence-write failures are asserted.
All transport is simulated; this is not SVT-001 evidence.

During development a post-start disconnect incorrectly returned runner error 3;
separating transport operations from evidence I/O corrected it to FAIL 1.
The first noisy wall-clock fixture exceeded the transcript cap before timeout;
its input rate was bounded so it checks the deadline. The independent cap test
still checks bounded output. These failures and their corrections are retained
here rather than represented as initial passes.

## Compiler isolation

`python3 tools/check_builds.py --output build/evidence/build-isolation-verified`
passed, exit 0. `build/evidence/build-isolation-verified/summary.json` retains
commands/exits, tool versions via referenced logs, firmware/source checksums,
compiler cache selections, 132 Flash bytes and 3 static RAM bytes. Separate
firmware/host outputs and maps remain alongside the summary. Both build orders
passed without deleting caches; incremental builds succeeded. A failing SDCC
sentinel in an isolated host PATH had zero invocations during configure/build
and all native tests. Host Ninja rules exclude device composition; the firmware
map excludes Unity and fakes. This closes IT-001 and IT-002, not target SVT.

The initial evidence checker assumed a CMAKE_C_COMPILER cache entry for SDCC;
this toolchain uses STM8_SDCC. The lookup was corrected and all checks rerun in
a new directory. `build/evidence/build-isolation/` preserves that failed attempt.

## Environment and target prerequisites

Read-only inspection found no `docker`, `podman` or `devcontainer` executable,
no `/var/run/docker.sock`, and no `/dev/ttyUSB*` or `/dev/ttyACM*` nodes. No
compatible test image, board wiring/baud, voltage checks or programmer identity
were supplied. The foundation image intentionally has no UART driver.

IT-009 is NOT RUN: fresh container creation is unavailable. Existing-container
CLI builds/tests pass with the terminal sandbox's network restrictions; this is
not proof of fresh dependency setup or fresh-container offline acceptance.
Editor Build and Unit Tests were requested through the task API, but both start
and output lookup returned no terminal. Their editor execution is unverified;
the corresponding CLI commands and task definitions were checked instead.
The Dockerfile's python3-venv addition has not been validated by rebuilding it.

SVT-001 is NOT RUN. Wiring, power, programmer and compatible image identity are
unknown; port access is unavailable in this container. No image was flashed.
The reviewed procedure in `tests/validation/README.md` requires these checks,
explicit flash only when needed, reset/quiescence, exact serial configuration,
and preserved UART evidence. Missing prerequisites are not a target FAIL/PASS.

`python3 tests/validation/runner.py --output build/evidence/target-prerequisites`
returned 2 with NOT RUN, as expected. The retained `summary.json` records
`started: false` and null port/baud/firmware identity; `uart.jsonl` is empty.
This verifies preflight reporting only, not hardware execution despite the
default real-mode setting. No transport is opened when settings are absent.

## Final memory analysis

`cmake --preset firmware && cmake --build --preset firmware` and
`python3 tools/check_firmware.py build/firmware/firmware.ihx --map build/firmware/firmware.map`
exited 0 after final workflow edits. The incremental build reported no work.
ANA-001 passed its static scope: `cmake/target-memory.md` records vendor
regions, each allocated area, generated startup SP, call depth review, host
library exclusion and the unmeasured runtime stack/timing/power limitations.
Actual map/assembly are retained in `build/firmware/`; independent checksummed
build evidence is in `build/evidence/build-isolation-verified/`.

## Final regression

After the production 1 MiB cap assertion was added, host configure/build,
`ctest --test-dir build/host -V --no-tests=error --output-log build/host/regression.log`,
firmware configure/build and the firmware checker all exited 0. All 10 CTest
entries passed (3 unit, 7 integration). Expected nested deliberate failures are
asserted inside IT-003-discovery and do not indicate regression failure. The
retained verbose log contains every case, subprocess exit and measured deadline.
UT-003 now includes six checks, including the actual production transcript cap.
No pre-existing tests were present; this establishes the regression baseline.
IT-009-dependencies verifies pinned inputs only and is not the full IT-009 case.

## Final inspections

GitHub Copilot reviewed the implemented ownership folders, portable includes,
ignore rules, CMake targets/presets, task dependencies, flash helper, dependency
pins, target prerequisites and every requirement/test mapping on 2026-11-23.
INS-001 through INS-004 pass their inspection scope; detailed findings and
all 18 case outcomes are in `tests/traceability.md`. Editor execution and target
execution remain unverified. Editor diagnostics reported no errors in the
queried authored sources/configuration; executable builds/tests are the primary
verification, not the absence of editor diagnostics.

`openspec validate stm8-project-foundation --strict` passed. A Node-based join
of spec requirement headings, test-plan case headings and traceability table
rows confirmed 10/10 requirements and 18/18 cases mapped. Traversal of the
parsed VS Code task dependency graph confirmed no transitive test-to-Flash
dependency. An initial inline Node command hit shell escaping of `!==` before
execution; using an equivalent comparison fixed the invocation, with no source
or acceptance change.

## Acceptance review and remaining work

Reviewed all SWR-001 through SWR-010 acceptance criteria against the implemented
source, tests and evidence. Available host/static checks pass; no acceptance
criteria were removed. The executed failure history above was repaired and
rerun, while the two unavailable execution cases remain explicitly NOT RUN.

- IT-009 needs a newly built container/workspace, dependency setup, network-off
	repetition, and observable non-hardware editor task execution. Existing
	container tooling versions are recorded but the pre-existing Dockerfile's
	upstream branch/latest dependencies are not immutable. No fresh setup claim
	or dependency-reproducibility guarantee is made.
- SVT-001 needs a supplied compatible image, verified board/wiring/power/baud,
	accessible serial device and identified programmer. No UART implementation or
	hardware workaround was added. Obtain these prerequisites before executing
	the documented explicit target procedure.
- Runtime stack high-water usage, timing and power remain unmeasured; the map
	review checks allocation only. Native success does not prove SDCC semantics
	on silicon. The no-nonce UART contract requires reset/quiescence and cannot
	distinguish delayed matching responses from prior external invocations.

OpenSpec implementation status is 21/23 tasks complete, with 4.4 and 5.4 left
unchecked. SWR-006/SWR-009 target coverage and SWR-010 fresh-environment coverage
remain incomplete. Preserve ignored evidence before deleting build outputs.