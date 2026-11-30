# Design: add-window-sensor

## Overview

Replace the production counter loop with an event-driven sensor controller.
Keep the existing counter, parser, UART adapter and their tests for validation.
The confirmed behavior is defined in the three specification deltas. This is a
design for review, not implemented firmware or evidence of hardware operation.

Observed starting points: src/main.c continuously steps the counter and polls
validation_service; src/platform/stm8/uart.c uses the ST GPIO/CLK/SYSCFG/USART
APIs; CMake builds applicable ST modules into a static archive. Host tests use
Unity and link-time platform fakes. There are no current sensor, CC1101, ADC
battery, timer or application ISR implementations.

## Architecture / module changes

Paths below describe proposed implementation ownership, not files created here.

| Module | Responsibility | Change |
|---|---|---|
| src/app/sensor.c | Startup, accepted events, message sequencing, independent LED/TX completion | New portable state machine, SWR-021/025/027..029/032 |
| src/app/inputs.c | Independent debounce and button gesture recognition | New portable module, SWR-020/022 |
| src/app/identity.c | Incremental CRC-32/ISO-HDLC over supplied UID bytes | New, SWR-023 |
| src/app/packet.c | Field validation, battery quantization, five-byte serialization | New, SWR-024/025 |
| src/app/radio.c | CC1101 transaction state, configuration table and deadlines | New portable protocol logic over SPI interface, SWR-026/027/032 |
| include/platform/ | Board, time/events, UID, battery and SPI contracts | New standard-C interfaces; no ST types or ISR syntax |
| src/platform/stm8/ | Board, SPI, ADC, timer, EXTI, UID and sleep adapters | New target-only implementations, SWR-018/019/023/025/029 |
| src/main.c | Production composition and event loop | Replace counter loop; no UART paths |
| Validation entry point / diagnostics | Shared sensor plus LOG event formatter and existing smoke service | Separate target composition, SWR-011/014/030/031 |
| CMakeLists.txt / CMakePresets.json | UART-gated source lists and isolated output directories | Default firmware=Release; add firmware-debug preset |
| tests and tools | Portable tests, target link checks, profile-aware evidence | Extend established helpers, preserve original cases |

Keep driver archive/provenance checks intact. No vendor edits or build-system
restructuring are preauthorized to solve a later size failure.

## Diagrams

| Diagram source | Purpose | SWR IDs |
|---|---|---|
| [Architecture](diagrams/architecture.puml) | Portable logic, target adapters and profile ownership | SWR-018..032, SWR-011/014 |
| [Message lifecycle](diagrams/message-lifecycle.puml) | Battery-before-load ordering and separate LED/radio completion | SWR-025/027..032 |

Sources are self-contained and retained with the change. Rendering is optional;
no rendering or PlantUML syntax validation is claimed. Generated images, if
requested later, belong under build/.

## Interfaces

Use fixed-size state and explicit result enums. Link-time fakes follow the
existing platform pattern; do not introduce a general service framework.

- Input snapshots contain level, last-edge tick and a generation counter for
  PA2 and PA3. ISR updates and foreground snapshots are atomic under short
  critical sections. Re-reading the pin at debounce expiry checks stability.
- Time is supplied to portable logic; comparisons use wrap-safe elapsed-time
  arithmetic. No absolute-time scheduling depends on a clock that stops in Halt.
- A semantic event contains cause, command and accepted reed state. A packet
  becomes immutable after its fresh battery measurement and serialization.
  The same five bytes feed the radio FIFO and validation LOG formatter.
- UID adapter reads exactly 12 bytes at 0x4865..0x4870 in ascending order.
  Stream bytes through a bitwise CRC to avoid a 1 KiB table. Store the resulting
  four-byte ID in RAM; no write/unlock operations for EEPROM, Flash or option bytes.
  Address provenance is the owner's 2026-11-30 clarification, not independent
  manufacturer verification. Capture target bytes and compare with a host CRC.
- Battery adapter exposes start/poll/result and an explicit error. The portable
  encoder takes integer millivolts: clamp at 1800/3300, otherwise compute
  (millivolts - 1800 + 50) / 100 with sufficiently wide unsigned intermediates.
- SPI adapter controls CSn separately from transfer; exposes bounded ready and
  transfer operations. CC1101 SO-ready checks occur before clocking commands.
- Foreground owns radio state and all SPI transactions. ISRs never invoke
  UART, SPI, CRC calculation, delay loops or packet encoding.

### Radio configuration

The following values derive from the agreed settings and CC1101 SWRS061I.
They are a core configuration, not a claim that all ancillary RF settings are
validated. ANA-005 reviews the full table and board matching before hardware use.

| Register / field | Value | Meaning |
|---|---|---|
| FREQ2/FREQ1/FREQ0 | 0x21/0x67/0x62 | 868.499817 MHz nominal with 26 MHz crystal |
| CHANNR | 0x00 | No frequency offset |
| SYNC1/SYNC0 | 0xD3/0x91 | Repeated to D3 91 D3 91 |
| PKTLEN | 0x05 | Five payload bytes |
| PKTCTRL0 | 0x44 | Whitening, CRC, normal fixed-length packet mode |
| MDMCFG4/MDMCFG3 | 0xC5/0x93 | 101.5625 kHz bandwidth, 1249.074936 baud |
| MDMCFG2.MOD_FORMAT / SYNC_MODE | 1 / 3 | GFSK, 30/32-bit sync qualification |
| MDMCFG1/MDMCFG0 | 0xC2/0xF8 | FEC, eight preamble bytes, 199.951172 kHz spacing |
| DEVIATN | 0x35 | 20.629883 kHz nominal deviation |
| PATABLE[0] / FREND0.PA_POWER | 0x50 / 0 | TI reference setting for 0 dBm at 868 MHz |
| IOCFG0.GDO0_CFG | 0x06 | Sync assertion and end-of-packet deassertion |
| MCSM1.TXOFF_MODE | 0 | Return to IDLE after packet, then command sleep |

Set remaining MDMCFG2 bits deliberately and document their retained/reset
values. Explicitly document calibration policy, frequency offset, test registers,
SPI timing and unused GDO settings. No receive window or WOR operation is needed.
TX FIFO is filled with all five bytes before STX, so an empty FIFO cannot extend
the preamble indefinitely. The hardware adds CRC and FEC termination/padding:
5 payload + 2 CRC + 1 termination becomes 16 coded bytes; with 8 preamble and
4 sync bytes, nominal airtime is about 179.33 ms. The payload is still five bytes.

Wake uses CSn low and bounded SO-ready wait; reset follows the datasheet reset
sequence. Clear stale GDO events before arming a new transaction. Capture both
GDO edges, associate them with the current transaction, and confirm stable IDLE
and no underflow before normal sleep. A low GDO pin alone is not proof of TX.
Enter SPWD from IDLE, then release CSn high. PATABLE[0] is retained across sleep;
other PATABLE entries are not needed. GDO configuration must not leave a clock
output toggling while quiescent.

CC1101 errata SWRZ020E: use stable repeated reads for changing status fields,
bounded by the operation deadline; do not rely on transient MARCSTATE snapshots.
Allow automatic packet completion rather than cutting TX short at LED expiry.
After a fault-induced abort, reset/reinitialize before another packet rather
than assuming the modulator/FIFO state survived. RX FIFO and WOR errata do not
justify receive logic in this transmit-only sensor; note them for test receivers.

### Build profiles and UART

Exactly two builds exist: Release (production) and Debug (validation). These
names select UART availability, not different compiler configurations. Share
toolchain, optimization, debug-symbol settings and other compiler/linker policy;
do not use CMake Release/Debug defaults that introduce different flags. Only the
UART feature selection and its dependent source linkage differ functionally.
Sensor logic, radio settings, timing and recovery policy remain identical.
All production/validation references, including diagrams, denote these builds.

Keep firmware preset/output at build/firmware as the default Release image.
Add firmware-debug with a distinct build/firmware-debug directory and
explicit profile metadata in build evidence. Neither build nor any host test
invokes flashing. Preserve the existing firmware.ihx filename within each
directory; record profile plus SHA256 rather than inferring identity from filename.

Production omits UART adapter, diagnostic formatter, smoke parser/service and
counter demonstration from its linked application. Merely compiling USART into
the driver archive is allowed; linking or calling it in production is not.
Validation shares the sensor core, includes the existing vendor UART adapter
and handles RUN:SVT-001 with unchanged structured responses. It may keep UART
RX available and therefore is not representative of production sleep current.
Existing UART fail-stop and baud contracts remain in validation; do not silently
change SWR-016 while adding sensor radio-failure recovery.

LOG:TX:<10 uppercase hex digits>:EVENT=<cause> plus LF is a proposed formatting
choice captured in SWR-031. Emit once per actual attempted radio packet, after
sampling and encoding. A failed ADC has no valid packet and gets an error log,
not a fabricated TX log. LOG lines never imply gateway acknowledgement and
cannot satisfy the TEST protocol. Drain UART before stopping its clock.

## Hardware dependencies

| Peripheral / hardware | Usage | Host-test strategy |
|---|---|---|
| PB0 | Active-high LED; preload low before enabling output | Trace LED transitions and deadlines |
| PA2 / PA3 | Active-low contacts; PA2 external 2.2 Mohm + 1 nF, PA3 internal pull-up | Timestamped edge and level fakes |
| PB1 | CC1101 GDO0, EXTI pin 1 | Scripted stale, missing and valid edge pairs |
| PA2 / PA3 EXTI | Pin 2 / pin 3, both edges | Event-latch tests plus target vector inspection |
| PB4..PB7 SPI1 | Software CSn and mode-0, MSB-first SPI | Recorded command/CSn/ready trace |
| Grounded GPIO | PB2/PB3/PC0/PC1/PC4/PD0 input, no pull-up/interrupt | Configuration inspection, target pin test |
| PA0 / PA1 | Preserve SWIM and reset | Inspection; no test repurposes them |
| ADC1 internal reference | Infer VDD without a board divider | ADC-code/error fake and host arithmetic oracle |
| HSI / TIM4 | Proposed 1 ms active-work tick; Wait between work | Virtual clock; target timing captures |
| Halt / EXTI | Production idle wake with timer disabled | Sleep-race injection plus target wake test |
| USART1 PC5/PC6 | Validation-only 115200 8-N-1 | Existing UART fake and real validation transcript |
| Factory ID | Owner-specified 0x4865..0x4870 | Guarded 12-byte fixture and target readback |

ADC uses the internal reference as a measured channel with VDD as ADC reference.
Configure 12-bit conversion and use nominal VREFINT of 1.224 V (DS9178,
Table 42): VDD = (1.224 V x 4095) / ADCVREFINT, equivalently
VDD_mV = (1224 x 4095) / ADCVREFINT. Obtain
the selected channel/routing and reference startup/sample times from RM0031.
Evaluate the multiplication and division with 32-bit intermediates; reject zero
and codes outside 1..4095, and disable ADC/reference buffer when done. Do not invent a
factory calibration address. Characterize absolute error before approving a
physical accuracy criterion; 4-bit quantization alone cannot establish accuracy.

The reed RC charging time constant is 2.2 ms, not a substitute for software
debounce. Its closed-contact pull-up current is VDD / 2.2 Mohm (about 1.36 uA
at 3 V); account for that and GPIO leakage in power measurements. Do not enable
PA2's internal pull-up. PC5/PC6 production idle bias should be selected during
board review to avoid floating input current or externally driven contention;
production never enables their UART function.

## Timing and concurrency

- After safe GPIO initialization, start the 1000 ms LED deadline and compute ID
  once. Initialize the radio and place it in sleep without sending a startup
  packet. Ignore reed/button activity during the 1000 ms startup indication.
  At its completion, clear stale input/gesture state and silently establish the
  current reed baseline. A held button must be released before a new press;
  the release emits no command. Then accept new 20 ms debounced transitions.
- Use TIM4/HSI while a debounce, gesture, LED, ADC or radio deadline is pending.
  Use Wait between interrupts rather than busy-spinning through the interval.
  Stop that timer and use Halt when no deadlines or eligible input work remain.
  No RTC, LSE or uncalibrated LSI dependency is needed for the initial design.
- Wake restores the required clock before SPI/UART/timing work. Tick time may
  pause in Halt because no timed work may be outstanding then. All elapsed
  comparisons must remain correct over tick wraparound.
- While idle, ISR latches record every latest edge generation; an edge back to the same
  sampled level still restarts debounce. Snapshot multi-byte time/event state
  under short critical sections on the 8-bit MCU. volatile alone is insufficient.
- Debounce runs separately for each input. Button long threshold is 2000 ms;
  double window is 400 ms from first accepted release. At the exact double
  boundary, process an accepted second press before expiring the single timer.
- Request pair only on the second debounced short release. If that second
  press reaches 2000 ms, request unpair only, suppressing pair and the single
  status; continued hold and release produce no further command. After pair,
  a third press during busy is ignored; a fresh idle-time press starts a new
  gesture, respecting release-before-rearm. No triple-press recognizer is needed.
- Message sequence: select one recognized event and enter busy; sample battery
  with radio asleep and LED off;
  encode packet; start 200 ms LED and radio wake/TX. Maintain independent
  led_done and tx_done flags. Radio sleeps immediately on local completion.
  New transmission cannot begin until the previous LED pulse is finished,
  because the next battery measurement requires LED off and radio asleep.
- Pending-event capacity is zero. Discard reed/button activity during busy,
  from battery sampling through both LED/TX completion or bounded failure
  recovery. Do not buffer, replay, mutate the active event or send catch-up
  status. Keep GDO0, timers and peripheral completion/recovery serviced.
  Recognition before selecting an event is not busy, so debounce and button
  single/double/long timing remain operational.
- At busy exit, atomically clear stale contact/gesture state and re-baseline
  the reed from its current pin level without emitting an event. A button held
  at re-arm must be released before another press is recognized. Coordinate
  the re-arm snapshot with interrupts so subsequent idle-time edges are not
  erased. Use the same silent baseline and release-before-rearm rules when
  the startup indication completes.
- Interrupt sources remain active during normal event work. Sleep uses a
  target-reviewed atomic check-and-sleep sequence; do not implement a simple
  enable-interrupts then HALT gap. Inspect generated SDCC instructions against
  STM8 HALT/WFI semantics and test an interrupt at each transition boundary.
- Held-low contacts use edge interrupts, not falling/low-level sensitivity,
  preventing continuous interrupts after a long hold or closed reed.

## Resource impact

- Flash: maximum 8192 bytes including vectors. Existing UART image used 3419
  bytes, but that is not a sensor budget estimate. Whole-object driver linking
  makes early two-profile link/map checks essential. An overflow blocks progress;
  do not drop validation, interrupt behavior or vendor provenance to force a fit.
- RAM: ordinary static allocations below 0x0300; reserve 0x0300..0x03FF for
  stack. Use a five-byte packet, four-byte ID, one active event and no pending
  event queue or heap.
  Avoid printf, floating point, recursion and a large CRC lookup table.
- CPU: bitwise CRC is only 96 input bits at startup. ISR work is bounded and
  lightweight. Slow radio/ADC waits are foreground state transitions, not ISR loops.
- Power: production has no UART. Shut down unused peripherals before Halt,
  retaining EXTI wake sources and safe output levels. Do not disable BOR merely
  to reduce a current measurement without a separate electrical review.
- CR2032 plus 100 uF does not guarantee pulse support: evaluate minimum VDD
  during combined LED and approximately 16.8 mA reference TX load, including
  cold/depleted cell behavior. No lifetime or numerical sleep-current guarantee
  has been agreed. Analyze airtime/duty-cycle rules for the deployment region
  before field use; no regulatory compliance is claimed by this change.

## Error handling

Use named non-renewable deadlines. The owner selected ADC conversion 10 ms,
SPI transfer 10 ms, TX completion 300 ms and failure shutdown 100 ms.
The 100 ms shutdown budget starts at failure detection and covers all cleanup
steps together, including attempted reset/shutdown; nested waits cannot renew
or extend it. At expiry, stop cleanup attempts, release CSn and preserve safe
GPIO state. The LED retains its independent indication deadline, so shutdown
completion alone does not authorize premature idle/re-arming while LED work
remains. A new event may be accepted after recovery and indication complete.

Radio SO-ready timeout is 10 ms per readiness wait, separate from SPI transfer.
Measure elapsed time from the start of the readiness wait; repeated SO/MISO
polls cannot restart the deadline. Cleanup readiness waits are also capped by
the remaining 100 ms total shutdown budget. The owner approved these definitions:

| Timeout | Starts | Successful completion |
|---|---|---|
| ADC, 10 ms | Begin measurement, including internal-reference startup | Valid ADC result available |
| Radio-ready, 10 ms | Begin SO/MISO readiness wait during wake/reset | SO/MISO indicates ready |
| SPI, 10 ms | Begin complete SPI transfer after radio readiness | Last byte finishes |
| TX, 300 ms | Issue STX | Local packet completion confirmed |
| Shutdown, 100 ms | Detect failure | Shutdown cleanup finishes |

SPI timing covers the whole transfer, not each byte; polling does not renew
any deadline. Timer definitions are resolved; R3 now covers only physical
timing/ADC/RF tolerances. A missing GDO
must not keep the LED on or CPU active indefinitely. A stuck-ready poll must
not mask input interrupts or postpone LED deadlines for its entire timeout.

On radio failure, record local failure, perform bounded reset/shutdown, release
CSn, and preserve the ability to respond to later events. A dead radio cannot
be guaranteed asleep by firmware; distinguish attempted shutdown from measured
sleep. On ADC error, suppress malformed packets and log the cause in validation.
No automatic retransmission is permitted, including after an uncertain TX
outcome. A failed event is discarded, not replayed after reset or after the
fault disappears. Reinitialization needed for a later, newly accepted event
does not authorize resending the failed packet. ADC failure sends no packet.

## Testability

Compile portable modules under the existing host C99/Unity setup with platform
fakes. Inject time, edges, UID bytes, ADC samples, SPI replies and GDO events.
Assert the exact radio/LED/measurement ordering, not only the final state.
Target build/assembly inspection verifies vectors and hardware adapters without
pretending that register mocks prove electrical operation. SVT uses separately
authorized physical hardware; production sleep tests have no UART requirement.
Validation transcripts and external receiver/analyzer evidence are correlated
by image hashes, event sequence and timestamps.

## Review gates before dependent implementation

R1 is resolved: the owner selected zero pending events and ignore-while-busy
behavior, with no catch-up report, silent reed re-baselining and button
release-before-rearm. UT-008 and IT-013 verify it under SWR-021/022/029.
Busy-time changes may remain unreported until a later eligible event.

R2 is resolved: the owner approved pair on the second short release, unpair
only for a second long hold, busy-time third-press discard and a new gesture
for a fresh idle press. Startup activity is ignored; startup completion silently
baselines the reed and requires release of a held button before a fresh press.
UT-007/008, IT-013 and SVT-002/003 cover SWR-022/028/029. These cases are planned,
not executed.

The following material edge cases were not decided in the conversation. These
are explicitly unresolved, not accepted defaults. Planning artifacts can be
reviewed now; implementation of affected behavior must wait for these decisions.

| Gate | Decision needed | Recommendation for review | Affected checks |
|---|---|---|---|
| R3 | Physical timing/ADC/RF tolerances | Retain approved timeout values and start/end definitions, plus no retransmission; approve physical limits before hardware acceptance tests | SWR-025/026/028/032, ANA-004/005, SVT-004/005/007 |

Reflect approved R3 decisions in the deltas and test plan before dependent
implementation or acceptance tests.

## Alternatives considered

- Persistent hashed ID: unnecessary; owner chose deterministic per-boot CRC
  with no nonvolatile write. No EEPROM provisioning fallback is introduced.
- Production UART: explicitly rejected by the owner's latest clarification.
- Contact polling: rejected in favor of EXTI wake; timed debounce is still needed.
- One timer controlling both TX and LED: rejected; either may complete first.
- RTC/LSI timing during active transactions: defer optimization; HSI-timed Wait
  avoids assuming LSI accuracy, and Halt still provides event-driven idle.
- Gateway ACK and persistent pair state: out of scope for a transmit-only sensor.