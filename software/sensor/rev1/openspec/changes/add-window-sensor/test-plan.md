# Test Plan: add-window-sensor

## Test environment

### Host unit tests

- Ubuntu x64, native GCC C99, Unity and standard-library Python as in the
  current tests/CMakeLists.txt. No ST register headers or SDCC in native tests.
- Configure/build: cmake --preset host; cmake --build --preset host.
- Run: ctest --test-dir build/host -L unit --output-on-failure --no-tests=error
  and separately -L integration with the same failure flags.
- Individual CTest selection uses the permanent ID, e.g. -R '^UT-009$'.
  New IDs must be registered with suite labels, timeouts and discovery checks.
- Use virtual time, link-time platform fakes and deterministic scripted edges;
  no wall-clock sleeps or attached equipment in UT or host IT.

### Target validation

- STM8L051F3P6 with the agreed board and 26 MHz CC1101, CR2032 and 100 uF.
- ST-Link V2, authorized use of existing tools/flash.sh; never flash automatically.
  Build Release (production) with firmware preset; proposed firmware-debug
  preset produces Debug (validation). These names denote exactly two builds
  with identical compiler settings and UART enabled only in Debug.
  Record profile and SHA256 before any test.
- Validation-only UART: PC5 TX, PC6 RX, 115200 baud, 8-N-1, no flow control;
  confirmed safe adapter levels, shared ground, no back-powering through UART.
- Equipment: programmable contact stimulus or switches, logic analyzer for
  PA2/PA3/PB0/PB1/SPI, matching CC1101 receiver or RF analyzer, DMM, oscilloscope
  and current measurement fixture. Lab supply substitutes for the cell only
  with the battery removed and within both devices' operating limits.
- Production has no UART. Observe radio, pins and current externally. Debugger
  attachment and validation instrumentation can change sleep behavior; disconnect
  them for production power measurements and record fixture loading.
- Owner-approved limits (2026-12-01): ADC-derived supply voltage error at most
  +/-0.05 V before packet quantization, physical timing error at most +/-1 ms,
  and carrier frequency within +/-0.5 MHz of 868.5 MHz (868.0..869.0 MHz).
  Software deadlines and exact host-test boundaries remain unchanged.
- RF output power is accepted within +/-0.5 dB of the 0 dBm target (approved
  2026-12-01); record supply, temperature and measurement point with each result.
- Record reference measurements and instrument uncertainty with each physical
  result; uncertainty does not enlarge these limits. Characterization may proceed,
  but cannot be relabeled PASS against thresholds chosen after seeing results.

## Test traceability matrix

All cases below are planned, not executed. R1 is resolved as zero pending events
and ignore-while-busy. R2 gesture/startup rules are approved; R3 is resolved
(output power +/-0.5 dB around 0 dBm).

Selected firmware limits: ADC 10 ms, SPI 10 ms, radio SO-ready 10 ms,
TX completion 300 ms, total
failure shutdown 100 ms from detection, and no automatic retransmission.
Timer start/end definitions are approved: ADC from measurement preparation
(including reference startup) to a valid result; radio-ready from beginning the
readiness wait to SO/MISO ready; SPI from transfer start after readiness through
the last byte of the complete transfer; TX from issuing STX to confirmed local
completion; shutdown from failure detection to cleanup completion. Polling
renews no deadline. Physical timing +/-1 ms, ADC voltage +/-0.05 V, RF
carrier-frequency +/-0.5 MHz and RF output-power +/-0.5 dB tolerances are approved.
Do not treat approved limits as measured evidence.

| Requirement ID | Test ID | Type | Location | Status |
|---|---|---|---|---|
| SWR-018 | INS-008, IT-014, SVT-002 | INS/IT/SVT | Source, cross-build, target | NOT RUN |
| SWR-019 | INS-008, IT-014, SVT-003 | INS/IT/SVT | Source, cross-build, target | NOT RUN |
| SWR-020 | UT-006, IT-013, SVT-003 | UT/IT/SVT | Host, target | NOT RUN |
| SWR-021 | UT-008, IT-013, SVT-003/004 | UT/IT/SVT | Host, target | NOT RUN |
| SWR-022 | UT-007, IT-013, SVT-003/004 | UT/IT/SVT | Host, target | NOT RUN |
| SWR-023 | UT-009, INS-008, SVT-004 | UT/INS/SVT | Host, inspection, target | NOT RUN |
| SWR-024 | UT-010, IT-013, SVT-004 | UT/IT/SVT | Host, target | NOT RUN |
| SWR-025 | UT-011, IT-013, ANA-004, SVT-005 | UT/IT/ANA/SVT | Host, analysis, target | NOT RUN; +/-0.05 V accuracy limit approved |
| SWR-026 | UT-012, IT-014, ANA-005, SVT-004 | UT/IT/ANA/SVT | Host, cross-build, target | NOT RUN; +/-0.5 dB output-power limit approved |
| SWR-027 | UT-012, IT-013/014, SVT-004/006 | UT/IT/SVT | Host, cross-build, target | NOT RUN |
| SWR-028 | UT-008, IT-013, SVT-002/006 | UT/IT/SVT | Host, target | NOT RUN; +/-1 ms timing limit approved |
| SWR-029 | UT-008, IT-013/014, ANA-004, SVT-006 | UT/IT/ANA/SVT | Host, cross-build, target | NOT RUN |
| SWR-030 | IT-015, INS-009, ANA-004, SVT-001/006 | IT/INS/ANA/SVT | Builds, target | NOT RUN |
| SWR-031 | UT-013, IT-016, SVT-001/004 | UT/IT/SVT | Host, target | NOT RUN |
| SWR-032 | UT-012, IT-013/014, ANA-004, SVT-007 | UT/IT/ANA/SVT | Host, cross-build, target | NOT RUN; +/-1 ms timing limit approved |
| SWR-011/014 | UT-004, IT-010/015, INS-007, SVT-001 | UT/IT/INS/SVT | Host, target | NOT RUN on new profiles |
| SWR-001..009, SWR-012/013/015..017 | Retained regression cases below | UT/IT/INS/ANA/SVT | Existing ownership | NOT RUN on change |

## Test cases

### UT-006 - Independent input debounce
- **Requirements / type / execution:** SWR-020; UT; host x64.
- **Setup:** Production input logic with virtual clock and two independent edge streams.
- **Procedure:** Exercise stable 0/1, 19/20/21 ms intervals, repeated bounce,
  an edge returning to the sampled level, simultaneous inputs and tick wrap.
- **Expected / pass criteria:** No acceptance before 20 ms of stability; exactly
  one acceptance at expiry; every intervening edge restarts only its own timer.
- **Evidence:** Unity assertions and deterministic edge trace.

### UT-007 - Button gestures
- **Requirements / type / execution:** SWR-022; UT; host x64.
- **Setup:** Debounced edge input to production recognizer; virtual time.
- **Procedure:** Single short press; second press at 399/400/401 ms after release;
  holds at 1999/2000/2001 ms; prolonged hold and release; boundary tick wrap.
  Test second short release and second holds at 1999/2000/2001 ms; a third
  press during busy versus a fresh idle-time press; a button held through
  startup and its release followed by a new press.
- **Expected / pass criteria:** Exact command/count/deadline per SWR-022;
  single is deferred, double suppresses single, long emits once and suppresses
  release status. Pair occurs only on the second short release; a second long
  hold produces unpair only. Busy-time third presses are ignored; a fresh
  idle-time press starts a new gesture. A startup-held button emits nothing
  until released and newly pressed; the release itself emits no command.
- **Evidence:** Unity output with input times and emitted semantic events.

### UT-008 - Sensor lifecycle
- **Requirements / type / execution:** SWR-021/022/028/029; UT; host x64.
- **Setup:** Fake LED, radio completion, time and input edges; no pending-event queue.
- **Procedure:** Test startup at 999/1000/1001 ms; both reed directions; unchanged
  reed; TX completion at 150 and 250 ms with 200 ms LED; repeated wakes;
  interrupt injected before/at/after idle decision. Inject reed/button activity
  during ADC, TX, LED-only wait and recovery; test re-arm boundaries, changed
  reed level and held button at busy exit. Change inputs during startup,
  including immediately before/after its end; hold the button across startup.
  Make each recognized single/double/long command eligible in the same idle
  processing cycle as each reed direction. Also test a reed transition with
  only a raw button edge or unfinished gesture, and button activity after a
  reed event has already begun battery sampling.
- **Expected / pass criteria:** No synthetic startup packet; distinct accepted
  idle-time reed events unless a same-cycle button command takes priority;
  LED and radio deadlines independent; no early Halt or
  lost eligible idle wake. Busy activity causes no deferred packet or ADC sample;
  active packet stays immutable and GDO/timers continue. Re-baseline reed silently,
  require button release before a fresh press, and accept new idle-time edges.
  Startup activity is never replayed; the reed baseline is its level at startup
  completion, with no report, and a held button requires release then a new press.
  Each simultaneous case selects exactly one button event with the newly
  accepted reed state, one ADC sequence and one packet; no separate reed status
  appears during processing or after re-arm. Unfinished gestures do not take
  priority. Button activity never preempts or mutates an already active event.
- **Evidence:** Exact state/action trace and Unity assertions.

### UT-009 - Identity CRC and extent
- **Requirements / type / execution:** SWR-023; UT; host x64.
- **Setup:** Bitwise production CRC; synthetic 12-byte UID; host CRC oracle
  using Python binascii.crc32; guarded read provider representing MCU addresses.
- **Procedure:** Standard 123456789 vector; all-zero/all-FF/ascending/mixed
  12-byte inputs; change each byte in turn; compare incremental and whole-buffer
  results. Record each adapter request and change adjacent guard bytes.
- **Expected / pass criteria:** Check value 0xCBF43926; agreement with oracle;
  exactly addresses 0x4865..0x4870 in order, unaffected by 0x4864/0x4871.
  Target adapter extent is also inspected in IT-014/INS-008, not inferred from a fake.
- **Evidence:** Test vectors, expected CRC values and read trace.

### UT-010 - Packet encoding
- **Requirements / type / execution:** SWR-024; UT; host x64.
- **Setup:** Production encoder with output guards.
- **Procedure:** All 3 commands x 2 valid reed states x 16 battery codes;
  IDs with distinct bytes, zero and 0xFFFFFFFF; invalid command/reed/code inputs.
- **Expected / pass criteria:** Exactly five output bytes and big-endian ID;
  example 12 34 56 78 2C; no writes outside output; reject invalid values.
- **Evidence:** Unity output and independent field decoding of every vector.

### UT-011 - Battery arithmetic
- **Requirements / type / execution:** SWR-025; UT; host x64.
- **Setup:** Production ADC conversion/quantization arithmetic with reference constants explicit.
- **Debug exception:** UT-011-debug compiles the hardware-free fixed adapter,
  verifies synthetic sample 1671 -> 2999 mV -> packet code 12 (3.0 V), repeated
  events, immediate completion, cancellation and invalid calls. It does not
  compile the STM8 ADC adapter or establish physical voltage accuracy.
- **Procedure:** Sweep millivolts across every 50 mV rounding boundary, clamps,
  1800/1850/3000/3300 mV; test zero/out-of-range ADC input and largest intermediates.
  Check the 12-bit conversion against (1224 x 4095) / ADCVREFINT in millivolts;
  include ADC code 1638 yielding 3060 mV and invalid codes 0 and 4096.
- **Expected / pass criteria:** Nearest step, upward ties, clamped 0..15;
  conversion uses nominal 1224 mV and full-scale factor 4095, not 1023;
  no division by zero, overflow or capacity-percentage interpretation.
- **Evidence:** Arithmetic oracle comparison and Unity results.

### UT-012 - CC1101 protocol and faults
- **Requirements / type / execution:** SWR-026/027/032; UT; host x64.
- **Setup:** Scripted SPI, SO-ready, GDO and time fakes.
- **Procedure:** Verify register fields; reset/wake sequence; complete FIFO before
  STX; sync/end event pair; stale/absent GDO; alternating status reads; stuck
  SO, SPI failure, underflow and recovery. Use the approved deadline constants.
  Exercise SO-ready at 9/10/11 ms and permanently not ready; verify failure
  by 10 ms if readiness is absent, with no deadline renewal on polling.
  During cleanup, verify even a new readiness wait cannot exceed the remaining
  total shutdown budget.
  Test shutdown at 99/100/101 ms from failure detection with stalled cleanup,
  repeated status reads and nested SPI waits; count STX commands before and
  after fault removal, including uncertain completion and a later new event.
- **Expected / pass criteria:** No ACK RX; correct SPWD/CSn sequence after local
  completion; no LED-driven abort; unstable reads retry only within bounds;
  failed transactions cannot complete successfully or wait indefinitely.
  Cleanup stops by 100 ms without restarting the budget; no automatic resend
  occurs, including after reset/fault removal. A new accepted event can transmit.
- **Evidence:** Command trace with deadline assertions against approved start/end definitions.

### UT-013 - Diagnostic formatting
- **Requirements / type / execution:** SWR-031; UT; host x64.
- **Setup:** Validation formatter with bounded buffer/stream fake.
- **Procedure:** All five causes; leading-zero and maximum-value payload bytes;
  exact size boundary and insufficient buffer capacity.
- **Expected / pass criteria:** Ten uppercase hex digits, exact EVENT token and
  one LF; no allocation, overrun or TEST prefix; no production dependency.
- **Evidence:** Byte-for-byte formatter assertions.

### IT-013 - End-to-end portable event composition
- **Requirements / type / execution:** SWR-020..022/024/025/027..029/032; IT; host x64.
- **Setup:** Real input, sensor, packet and radio modules with platform fakes.
- **Procedure:** Simulate each gesture and reed transition; change reed during
  button recognition; event during TX; compare chronological actions; inject
  ADC/radio failures, sleep-race edges and time wrap. Check zero-queue behavior
  throughout busy and at re-arm; exercise second-long-hold, third-press and
  startup-ignore/re-arm rules with the real composed recognizer.
  Align each recognized button command with each accepted reed direction in
  one idle cycle; check the selected cause and encoded reed bits. Contrast
  unfinished gestures and button activity arriving after ADC has started.
  Exercise ADC/SPI/TX 10/10/300 ms boundaries from the approved starting points;
  include reference startup in ADC time and all bytes in one SPI transfer budget.
  Verify no fabricated packet after ADC failure, no retransmission,
  and total failure cleanup <=100 ms even if LED indication is still active.
- **Expected / pass criteria:** Event cause/state preserved, ADC before LED/radio,
  packet bytes correct, independent completions, no fabricated samples or lost
  eligible idle-time events. Busy-time inputs are discarded without replay or
  catch-up reports; fresh events work after re-arm and approved bounded recovery.
  For same-cycle eligible reed/button events, button priority produces one
  immutable packet carrying the newly accepted reed state and button cause,
  with no additional reed-status packet or later replay. Priority is only for
  recognized commands and does not interrupt an already active event.
- **Evidence:** Native executable log and action-order trace; no hardware claim.

### IT-014 - STM8 adapter and vector integration
- **Requirements / type / execution:** SWR-018/019/023/026/027/029/032; IT;
  SDCC cross-build on host, plus assembly/map inspection (not target execution).
- **Setup:** Target-only adapter harness and production-generated assembly.
- **Procedure:** Verify vector linkage for EXTI1/2/3 and timer; GPIO masks;
  guarded UID range; SPI mode and software CSn; clock restoration; ISR save/return;
  atomic snapshots and sleep-entry instruction sequence. Inspect bounded MMIO waits.
- **Expected / pass criteria:** No duplicate/missing vectors, unsafe grounded
  GPIO writes, UID writes, wrong address/count or unbounded MMIO path. Each hardware
  operation matches selected-device definitions; native tests exclude adapters.
- **Evidence:** Build log, map, annotated assembly and source hashes.

### IT-015 - Build-profile isolation
- **Requirements / type / execution:** SWR-002/003/011/014/030; IT; host build tools.
- **Setup:** Fresh production, validation and native build directories.
- **Procedure:** Build in both orders; inspect source lists, link maps and
  profile metadata. Reject known production identity in UART test preflight.
  Compare compiler/linker configuration for Release and Debug, including
  optimization and debug-symbol settings. Allow only UART feature selection,
  its dependent source linkage, the fixed Debug versus real Release battery
  adapter, the Debug omission of the sleep adapter and sleep branch, output paths
  and profile metadata to differ. Reject ADC linkage in
  Debug and verify Release retains the real ADC setup/cleanup/deadline checks.
- **Expected / pass criteria:** Separate caches/outputs; production has no linked
  UART/diagnostic/smoke path; validation has them and shares sensor core.
  Identical toolchain/compiler policy; no implicit CMake build-type flag
  differences; shared sensor/radio/timing/recovery behavior except that Debug
  returns its fixed battery value immediately without measuring the supply.
  No automatic flashing/serial access; preflight returns NOT RUN before sending.
- **Evidence:** Commands, compared build settings, images, SHA256, maps and
  negative-preflight test output.

### IT-016 - Validation diagnostics and smoke coexistence
- **Requirements / type / execution:** SWR-006/011/014/031; IT; host x64.
- **Setup:** Shared sensor, validation formatter/service and existing fake UART.
- **Procedure:** Interleave each event LOG with valid, partial, erroneous,
  wrong-ID and stale smoke responses; inject UART TX failure.
- **Expected / pass criteria:** FIFO payload equals LOG bytes; causes match;
  only a fresh matching TEST response passes the runner; existing UART failure
  behavior and LF/CRLF parsing remain unchanged.
- **Evidence:** Host C/Python suite output and synthetic UART transcript.

### INS-008 - Board and identity inspection
- **Requirements / type / execution:** SWR-018/019/023; INS; source/document review.
- **Setup / procedure:** Compare board table, GPIO setup, interrupt routing,
  address arithmetic and generated UID reads to the owner-provided contract;
  verify 0x4865 + 12 - 1 = 0x4870 and no memory-programming path.
- **Expected / pass criteria:** Every pin and UID byte accounted for; preserve
  SWIM/reset, external reed bias, grounded inputs and address provenance.
- **Evidence:** Signed/attributed checklist with source locations and limitations;
  not a claim of manufacturer-guaranteed UID uniqueness.

### INS-009 - Profile and evidence review
- **Requirements / type / execution:** SWR-001/008/009/030; INS; repository review.
- **Setup / procedure:** Review README, tasks, presets, runner preflight and
  traceability after implementation; deliberately identify incompatible image.
- **Expected / pass criteria:** Default production and opt-in validation explicit;
  no fixture flash automation; unexecuted tests and unavailable equipment remain
  visible; each changed requirement has evidence or an explicit gap.
- **Evidence:** Checklist and linked build/test reports.

### ANA-004 - MCU resources, concurrency and battery analysis
- **Requirements / type / execution:** SWR-002/019/025/028..030/032; ANA; host analysis.
- **Setup / procedure:** Analyze both maps, worst interrupt/foreground call chains,
  tick wrap and sleep atomicity; derive ADC reference error budget, deadline
  bounds and HSI timing tolerances. Include grounded-reed current and board leakage.
- **Expected / pass criteria:** Flash within 0x8000..0x9FFF, static data below
  0x0300, stack reservation maintained, no heap/recursion; defendable concurrency
  and numerical limits. Unknown stack high-water or electrical data is not PASS.
- **Evidence:** Maps/assembly, calculations, approved +/-0.05 V voltage and
  +/-1 ms timing limits and physical follow-ups.

### ANA-005 - Radio configuration and errata analysis
- **Requirements / type / execution:** SWR-026/027/032; ANA; documentation/calculation.
- **Setup / procedure:** Decode full configuration table against supplied CC1101
  datasheet and errata; check all reset/retained bits, calibration, GDO0, PA index,
  packet overhead, SPI timing and operation deadlines; compute nominal RF values.
- **Expected / pass criteria:** Core values match design, five-byte FEC packet
  is valid, 179.33 ms nominal airtime explained, stable-read and abort hazards
  addressed. PA setting is reference-board guidance, not measured output power.
  Carrier-frequency acceptance is 868.0..869.0 MHz; output-power acceptance
  is +/-0.5 dB around 0 dBm (approved 2026-12-01), not yet measured.
- **Evidence:** Register worksheet, formula results and errata checklist.

### SVT-001 - Retained UART smoke regression
- **Requirements / type / execution:** SWR-006..009/011/014/030/031; SVT; validation target.
- **Setup:** Authorized validation image, confirmed UART wiring and image identity.
- **Stimulus / response:** RUN:SVT-001 with LF/CRLF; matching
  TEST:SVT-001:PASS or TEST:SVT-001:FAIL:counter. LOG lines are ignored as results.
- **Procedure:** Execute existing runner, including during ordinary sensor activity.
- **Timeout:** Existing 5 s overall deadline plus existing host scheduling tolerance.
- **Expected / pass criteria:** Fresh matching PASS, no stale/LOG acceptance;
  UART error and unavailable-image behavior preserved.
- **Evidence:** Existing runner transcript, summary and image hash; previous
  firmware PASS does not count for the new validation image.

### SVT-002 - Board startup and pin safety
- **Requirements / type / execution:** SWR-018/028; SVT; production target.
- **Setup:** Current-limited supply, analyzer on LED/CSn, inspected grounded GPIO registers.
- **Stimulus / UART:** Controlled power insertion/reset; UART expected absent.
- **Procedure:** Observe PB0 startup pulse, CSn inactivity, initial contact
  levels and no radio packet; inspect initialization for unsafe grounded-pin drive.
  Toggle reed/button during the startup pulse, leave reed changed and button
  held at its end, then release and apply new eligible input changes.
- **Timeout:** 5 s per power cycle.
- **Expected / pass criteria:** Startup pulse within 999..1001 ms inclusive;
  no grounded-pin pull-up/output conflict; radio asleep afterward. Low voltage
  on a grounded pin alone cannot prove it was not being driven high.
  No startup input is replayed; final reed state becomes the silent baseline.
  A held button requires release and a fresh press; new idle inputs work normally.
- **Evidence:** GPIO inspection plus waveforms, supply/current capture and image identity.

### SVT-003 - Physical interrupts and gestures
- **Requirements / type / execution:** SWR-019..022/029; SVT; validation and production targets.
- **Setup:** Repeatable contact stimulus, analyzer and matching radio receiver.
- **Stimulus / UART:** Both reed edges and three gestures; validation LOG causes
  and payloads expected, production UART silent. No new TEST command is assumed.
- **Procedure:** Apply 10 ms bounce followed by 30 ms stable input; exercise
  300/500 ms double intervals and 1.5/2.5 s holds; correlate accepted events,
  packets and interrupt wake. Physical timing error is at most +/-1 ms at
  debounce and gesture boundaries; host checks retain exact software boundaries.
  Start normal cases from idle. Inject reed/button changes while busy; leave
  the reed changed and button held through completion, then release the button
  and apply new idle-time edges. Observe that GDO/LED completion still proceeds.
  Test second short release versus second long hold and third presses during
  busy versus after return to idle, including a hold across busy exit.
- **Timeout:** 10 s per gesture; fixed capture deadline, not renewed by LOG traffic.
- **Expected / pass criteria:** Correct commands/counts and interrupt wakes,
  no bounce duplicates or held-low storms; busy-time activity causes no replay
  or catch-up packet, reed re-baselining is silent, and a held button requires
  release before a fresh press. Pair occurs on second short release; a second
  long hold produces unpair only. A fresh idle-time third press starts a new
  gesture; no triple-press command is emitted.
- **Evidence:** Timestamped input/LED/GDO/SPI traces, decoded packets and validation log.

### SVT-004 - On-air payload, UID and diagnostics
- **Requirements / type / execution:** SWR-021..024/026/027/031; SVT; both profiles.
- **Setup:** Matching receiver configured for FEC/CRC and fixed length, optional RF
  analyzer; authorized read-only debugger UID capture, then disconnect for runs.
- **Stimulus / UART:** Reed directions and all gestures; validation LOG:TX lines;
  production no UART. Gateway responses disabled.
- **Procedure:** Read exactly 0x4865..0x4870, calculate host CRC; power-cycle three
  times and compare IDs. Decode all five-byte messages and correlate UART/FIFO/RF.
  Check channel, sync/preamble and timing; measure RF output where equipment permits.
- **Timeout:** 10 s per event, including long-press stimulus.
- **Expected / pass criteria:** Stable UID/hash and big-endian ID; commands/reed/
  battery fields correct; valid receiver CRC, correct FEC settings; no ACK wait.
  Measured carrier frequency is within 868.0..869.0 MHz inclusive. RF power
  accuracy cannot pass from register readback or frequency acceptance; it
  requires a measurement within +/-0.5 dB of 0 dBm with conditions recorded,
  and measurements not executed remain NOT RUN. Multiple devices improve
  identity confidence but do not prove absence of hash collisions.
- **Evidence:** UID dump, independent CRC, image identities, RF/receiver captures,
  register readback and UART transcript where applicable.

### SVT-005 - Battery measurement and loading

Use Release for physical ADC accuracy, sequencing and loading measurements.
The owner-approved fixed Debug source reports code 12 regardless of supply and
cannot qualify these requirements. Debug-only observations are NOT RUN for ADC
qualification; injected host failures remain software-path tests only.
- **Requirements / type / execution:** SWR-025; SVT; target with controlled supply.
- **Setup:** Battery removed; safe lab supply, DMM and scope; ADC/reference setup
  inspected. Never drive beyond datasheet limits to test software saturation.
- **Stimulus / UART:** Trigger status at several safe voltages near 1.9, 2.4,
  3.0 and 3.3 V; decoded battery nibble and validation sample diagnostics if
  needed. Pure clamp extremes are host tests, not unsafe board stimulus.
- **Procedure:** Compare ADC estimate and nibble to DMM; capture sample timing
  relative to LED and CSn; repeat shortly after a previous transmission.
- **Timeout:** 10 s per event after supply stabilization.
- **Expected / pass criteria:** Sample precedes both loads, code follows rounding;
  ADC-derived voltage before packet quantization differs from the reference
  measurement by at most 0.05 V, not an assumed half-LSB of the packet encoding.
  Quantization boundaries affected by analog uncertainty are analyzed explicitly.
- **Evidence:** Supply/DMM readings, raw ADC values, derived voltage, packets and waveform.

### SVT-006 - Production sleep and pulse power
- **Requirements / type / execution:** SWR-027..030; SVT; production target.
- **Setup:** Confirm production hash, remove UART/debugger loading, use current
  fixture, analyzer and scope; test CR2032 plus 100 uF and approved depleted/cold conditions.
- **Stimulus / UART:** Startup, reed change, button gestures and wake near sleep
  entry; UART must remain silent. Keep contact stable after each event.
- **Procedure:** Observe local TX completion, 200 ms LED, CSn sleep sequence,
  subsequent quiescent current and wake. Exercise LED-first ordering using a
  separately identified test fixture if normal air timing cannot produce it;
  fixture evidence does not substitute for production power measurements.
- **Timeout:** 10 s active sequence plus a fixed 30 s idle capture per case.
- **Expected / pass criteria:** No truncated TX, MCU idle only after required
  completions, correct subsequent wake, no continuous activity, UART disabled.
  Message LED duration is within 199..201 ms inclusive; other physical timing
  checks use the approved +/-1 ms limit without changing software deadlines.
  Supply stays within approved operating margin with no unintended reset.
  Report measured sleep/current/energy; no unagreed lifetime or microamp target.
- **Evidence:** Current and voltage traces, minimum VDD, temperature/cell state,
  LED/GDO/SPI captures and profile/hash; instrument limitations stated.

### SVT-007 - Target fault recovery
- **Requirements / type / execution:** SWR-032; SVT; target with safe fault fixture.
- **Setup:** Approved deadlines and failure policy; isolate signals before
  fault injection. Never short opposing push-pull outputs to simulate stuck pins.
- **Stimulus / UART:** Missing radio readiness, missing GDO event and ADC failure
  through safe fixtures or explicitly identified fault-test images; validation
  failure LOG expected, never a success inferred from LOG:TX.
- **Procedure:** Inject one fault; measure deadline/recovery; remove fault and
  trigger a new event; verify reset/reinitialization before another transmission.
  First observe fault removal without a new event to check that no retransmission
  occurs; measure the total shutdown interval from failure detection separately
  from any remaining LED indication. Use the approved +/-1 ms physical timing
  tolerance without changing software budgets or their start/end definitions.
- **Timeout:** Capture limit 10 s per fault; acceptance uses the tighter approved
  firmware deadline, not this host timeout.
- **Expected / pass criteria:** Bounded wake time, safe pins/LED, later events
  serviceable, no false delivery claim. Unresponsive radio sleep is not asserted.
  Failure shutdown obeys the 100 ms total firmware budget and no failed packet
  is automatically resent; separate ADC/SPI/TX limits are 10/10/300 ms under
  their confirmed timer definitions.
- **Evidence:** Fault setup, image identity, traces, UART where available, recovery timing.

## Retained regression cases

Re-run UT-001..005; IT-001..008 and IT-010..012; ANA-001..003; applicable
INS-001..007; SVT-001 on the new validation image. SWR-010 and IT-009 remain
retired. Their IDs must not be reassigned. Existing test procedures remain the
source for unchanged cases; profile-aware preflight changes must preserve their
failure, NOT RUN and evidence semantics. Driver inventory/provenance and RAM
link-only harnesses remain required; never flash the RAM or archive probes.

## Test protocol and evidence

- Existing smoke request/result protocol is unchanged, with LF or CRLF input
  and LF output. LOG:TX and LOG error messages never satisfy TEST responses.
- Diagnostic causes are fixed ASCII tokens, hex payload is exactly ten digits;
  no free-form data requires escaping. Bound buffers and line length.
- SVT-002..007 use controlled physical stimuli and host-evaluated evidence;
  no fictitious target-side PASS response or unsupported RUN command is assumed.
  Reuse runner evidence formats via a stimulus/observation harness, without
  weakening the existing UART parser or enabling UART in production.
- Missing prerequisites before a run produce NOT RUN; missing approved criteria
  produce BLOCKED. Timeouts or transport/equipment loss after start produce FAIL.
  A human review must not turn a missing RF/measurement capture into PASS.
- Every evidence record includes case/SWR IDs, command or procedure, source and
  image hash, profile, tool versions, timestamps, serial settings where applicable,
  equipment and calibration, stimuli, tolerances, outcome and raw log locations.
- Logs go to unique build/evidence directories; use absolute output-log paths.
  Preserve failed attempts. Do not overwrite old PASS evidence with new claims.

## Test execution summary

| Test ID | Result | Date/build | Evidence / notes |
|---|---|---|---|
| UT-006..013 | NOT RUN | No implementation image | Host timing boundaries are specified; physical tolerances do not block virtual-clock checks |
| IT-013..016 | NOT RUN | No implementation image | Planned integration/profile checks |
| INS-008/009 | NOT RUN | No implementation image | Planning observations are not implementation inspection |
| ANA-004/005 | NOT RUN | No implementation image | Prior calculations are inputs, not completed analyses |
| SVT-002..007 | NOT RUN | No target run authorized | ADC, timing, carrier-frequency and output-power limits approved |
| Retained regressions including SVT-001 | NOT RUN | New profiles not built | Historical evidence retained, not reused as new PASS |

## Coverage / gaps

- Every added/modified requirement maps to a planned case and design owner.
- No firmware behavior is verified by this planning workflow. No failed test
  or target execution is claimed. OpenSpec validation checks artifact structure only.
- R1 zero-queue behavior is specified but not implemented or tested.
- R2 gesture/startup behavior is specified but not implemented or tested.
- ADC +/-0.05 V, physical timing +/-1 ms and carrier-frequency +/-0.5 MHz
  limits were approved on 2026-12-01; no physical results are claimed.
- RF output-power tolerance of +/-0.5 dB around 0 dBm was approved on
  2026-12-01 (R3 resolved); no physical result is claimed.
- UID source address/length are owner-supplied; readback and stability tests
  cannot prove global uniqueness or manufacturer support.
- Production radio power, sleep current, supply margin, ADC accuracy, interrupt
  stack high-water and low-temperature behavior require physical evidence.
- Regulatory compliance and lifetime targets remain outside the approved scope.