# Requirement Changes: Window Sensor

## ADDED Requirements

### Requirement: SWR-018 - Electrically safe sensor-board initialization
The firmware SHALL initialize and preserve the agreed board pin functions without
driving any grounded unused GPIO high or enabling its pull-up.

- **Verification:** INS, IT, SVT
- **Acceptance criteria:** Pin configuration and mode changes satisfy the board scenarios below.
- **Traceability:** INS-008, IT-014, SVT-002.

#### Scenario: Preserve the board assignments
- **WHEN** GPIO and peripheral configuration is established
- **THEN** the assignments are PB0 active-high LED; PB1 GDO0 input; PA2 active-low
  reed with internal pull-up disabled; PA3 active-low button with internal
  pull-up enabled; PB4 software CSn initially high; PB5/PB6 SPI outputs;
  PB7 SPI input. PB2/PB3/PC0/PC1/PC4/PD0 are inputs with no pull-up or interrupt.
  PA0 SWIM and PA1 reset are preserved. No SPI remap onto PA2/PA3 or PC5/PC6.

#### Scenario: Initialize the populated board
- **WHEN** reset is released and GPIO initialization runs
- **THEN** grounded pins remain non-driving, the radio is deselected before
  SPI activity, and only the specified button input receives an internal pull-up.

#### Scenario: Enter or leave low power
- **WHEN** the MCU changes operating mode
- **THEN** the assigned input polarity, grounded-pin safety and inactive CSn
  state are preserved outside an active radio transaction.

### Requirement: SWR-019 - Interrupt-driven external event capture
The firmware SHALL capture reed, push-button and GDO0 activity through hardware interrupts.

- **Verification:** INS, IT, SVT
- **Acceptance criteria:** PA2 and PA3 use both-edge interrupts; PB1 reports
  radio packet progress/completion. ISRs acknowledge their source and publish
  bounded event state without UART, SPI transactions or debounce delays.
  Stale GDO0 edges cannot complete a transaction that has not started.
- **Traceability:** INS-008, IT-014, SVT-003.

#### Scenario: Wake for contact activity
- **WHEN** either contact changes while production is asleep
- **THEN** its interrupt wakes the MCU and initiates debounce, without periodic
  active polling of otherwise stable contacts.

#### Scenario: Receive a radio interrupt
- **WHEN** PB1 changes during an active transmission
- **THEN** foreground logic evaluates the event in the context of that
  transaction; an idle or stale edge alone does not establish completion.

### Requirement: SWR-020 - Stable-input debounce
The firmware SHALL accept a reed or button state change only after the new input
level has remained stable for 20 ms.

- **Verification:** UT, IT, SVT
- **Acceptance criteria:** Each intervening edge restarts that input's stability
  interval; acceptance occurs at 20 ms, not before. Gesture deadlines are
  measured from accepted edges, independently for each input.
- **Traceability:** UT-006, IT-013, SVT-003.

#### Scenario: Contact bounces
- **WHEN** an input repeatedly changes before 20 ms of stability
- **THEN** no accepted transition occurs until the final level is stable for
  the complete interval, and no duplicate transition is emitted.
- **AND** physical timing error is at most +/-1 ms; software intervals and
  exact host-test boundaries remain unchanged.

### Requirement: SWR-021 - Report both reed transitions
The firmware SHALL request a status transmission for each accepted change of
reed state while idle, except when a button command takes priority in the same
processing cycle; busy-time activity is ignored under SWR-029.

- **Verification:** UT, IT, SVT
- **Acceptance criteria:** Both directions report the accepted state as below;
  unchanged levels and startup baselining produce no event.
- **Traceability:** UT-008, IT-013, SVT-003, SVT-004.

#### Scenario: Open and close the contact
- **WHEN** the reed is closed and subsequently opened, each stably for 20 ms
- **AND** each transition occurs while idle without a button command eligible
  in the same processing cycle
- **THEN** distinct closed and open status events are produced in that order.

#### Scenario: Button command and reed transition become eligible together
- **WHEN** a reed transition and a recognized button command become eligible
  in the same idle processing cycle
- **THEN** select the button command and include the newly accepted reed state
  in its packet. Do not send, queue or replay a separate reed-status packet.
  This applies to single, double and long button commands, not raw button edges.

### Requirement: SWR-022 - Exclusive button gesture classification
The firmware SHALL classify debounced button gestures into status, pair or
unpair commands without also emitting the constituent single-press command.

- **Verification:** UT, IT, SVT
- **Acceptance criteria:** The scenarios below yield one command per recognized
  gesture and include the current accepted reed state.
  Physical timing error is at most +/-1 ms; software thresholds and exact
  host-test boundaries remain unchanged.
- **Traceability:** UT-007, IT-013, SVT-003, SVT-004.

#### Scenario: Single press
- **WHEN** a short press is released and no second press is accepted within 400 ms
- **THEN** one status command is requested at window expiry, not on first release.

#### Scenario: Double press
- **WHEN** two short presses occur with at most 400 ms from first release to second press
- **THEN** one pair command is requested on the second debounced release,
  not on the second press; no single-press status command is requested.

#### Scenario: Second press becomes a long hold
- **WHEN** a second press is accepted within the 400 ms window and remains
  pressed for 2000 ms measured from its accepted press
- **THEN** request only unpair at that threshold. Do not request pair or the
  constituent single status; continued holding and release add no command.

#### Scenario: Third press after a double press
- **WHEN** two short presses have requested pair and another press occurs
- **THEN** ignore it if event processing is busy under SWR-029. A fresh press
  after return to idle starts a new gesture, subject to release-before-rearm
  if the button was held across busy exit. No triple-press command exists.

#### Scenario: Long press
- **WHEN** the accepted pressed state persists for 2000 ms
- **THEN** one unpair command is requested; continued holding and release do
  not produce another command from that hold.

#### Scenario: Button activity during an active event
- **WHEN** button activity occurs after an event has begun battery sampling
- **THEN** apply SWR-029 busy-time discard; button priority does not interrupt
  the active event or mutate its packet.

### Requirement: SWR-023 - Deterministic volatile device identity
The firmware SHALL derive its 32-bit device ID once per boot using
CRC-32/ISO-HDLC over the 12 factory-ID bytes at 0x4865..0x4870 in ascending address order.

- **Verification:** UT, INS, SVT
- **Acceptance criteria:** Standard CRC and repeatable boot behavior as below.
- **Traceability:** UT-009, INS-008, SVT-004.

#### Scenario: Apply the identity algorithm
- **WHEN** the factory UID is hashed
- **THEN** use polynomial 0x04C11DB7, initial value 0xFFFFFFFF,
  reflected input/output, final XOR 0xFFFFFFFF (reflected implementation
  polynomial 0xEDB88320). Check value for ASCII 123456789 is 0xCBF43926.
  The resulting ID is retained in RAM with no Flash/EEPROM write or reserved-ID
  substitution. The address and length are the board-owner-supplied identity contract.

#### Scenario: Read exactly the identity range
- **WHEN** the MCU identity adapter supplies bytes to the CRC calculation
- **THEN** it reads exactly 12 bytes, beginning at 0x4865 and ending at 0x4870,
  without reading 0x4864 or 0x4871 or writing Flash, EEPROM or option bytes.

#### Scenario: Power-cycle the same MCU
- **WHEN** the same device boots repeatedly with the same identity algorithm
- **THEN** the transmitted ID is unchanged and no nonvolatile programming occurs.

### Requirement: SWR-024 - Five-byte wire encoding
The firmware SHALL serialize every radio message as the agreed five-byte payload.

- **Verification:** UT, IT, SVT
- **Acceptance criteria:** Exact field layout and known-vector result below;
  invalid command or reed values are rejected, not sent.
- **Traceability:** UT-010, IT-013, SVT-004.

#### Scenario: Serialize the packet fields
- **WHEN** a valid packet is encoded
- **THEN** bytes 0..3 are ID most-significant byte first.
  Byte 4 bits 7..6: status=00, pair=01, unpair=10, 11 reserved;
  bits 5..4: reed open=01, closed=10, 00/11 reserved;
  bits 3..0: battery code.
  Preamble, repeated sync, CRC and automatic FEC bytes are outside these five bytes.

#### Scenario: Encode a known packet
- **WHEN** ID is 0x12345678, command is status, reed is closed and battery code is 12
- **THEN** the payload is exactly 12 34 56 78 2C in transmission order.

### Requirement: SWR-025 - Pre-transmission battery measurement and quantization
Release firmware SHALL include a fresh pre-transmission battery voltage code in every
message. Debug SHALL report the fixed 3.0 V battery code 12 without ADC measurement.

- **Verification:** UT, IT, ANA, SVT
- **Acceptance criteria:** Release samples before loading, rejects ADC errors,
  and meets +/-0.05 V accuracy before quantization; Debug uses no ADC.
- **Traceability:** UT-011, IT-013, ANA-004, SVT-005.

#### Scenario: Sample before loading the battery
- **WHEN** a Release message is prepared
- **THEN** sample before LED activation and radio wake, with
  LED off and CC1101 asleep. Encode nearest 0.1 V step above 1.8 V, clamped to
  0..15, with exact halfway values rounded upward. Thus 1.8 V maps to 0,
  3.0 V to 12, 3.3 V to 15. This is voltage, not capacity percentage.

#### Scenario: Derive VDD from the internal reference
- **WHEN** a fresh Release battery measurement is converted
- **THEN** measure the nominal 1.224 V internal reference against VDD in
  12-bit ADC mode and calculate VDD = (1.224 V x 4095) / ADCVREFINT.
  Use 32-bit intermediates for the equivalent millivolt numerator 1224 x 4095;
  reject zero or out-of-range ADC codes instead of dividing by zero or
  fabricating a voltage. Reference tolerance remains part of the physical
  accuracy budget; 1.224 V is not a per-device calibrated value.

#### Scenario: Quantize and clamp
- **WHEN** the supplied measurement is 1800, 1850, 3000 or 3300 mV
- **THEN** codes are respectively 0, 1, 12 and 15; measurements below/above
  the range saturate rather than wrapping.

#### Scenario: Sequence a subsequent message
- **WHEN** a new Release event is recognized after return to idle
- **THEN** its fresh battery sample occurs with LED off and radio asleep;
  activity during the preceding busy interval cannot schedule this message.

#### Scenario: Fixed Debug battery reporting
- **WHEN** Debug prepares a message
- **THEN** use battery code 12 (3.0 V) without ADC/reference preparation or
  sampling. Each event uses the same fixed value, independent of supply voltage.
  Event/packet ordering remains shared; this synthetic value is not evidence
  of real battery voltage, ADC accuracy, timeout handling or production loading.

### Requirement: SWR-026 - Compatible radio configuration
The firmware SHALL configure the CC1101 for the agreed fixed-length 868.5 MHz link.

- **Verification:** UT, IT, ANA, SVT
- **Acceptance criteria:** Approved settings below match register readback and
  receiver decoding using documented nearest representable values.
- **Traceability:** UT-012, IT-014, ANA-005, SVT-004.

#### Scenario: Apply the approved settings
- **WHEN** the radio is configured
- **THEN** use 26 MHz crystal; channel 0; GFSK; nominal 1.25 kBaud;
  nominal 102 kHz RX bandwidth; deviation 20.63 kHz; target output 0 dBm;
  sync 0xD391, SYNC_MODE=3; eight preamble bytes; WHITE_DATA=1, CRC_EN=1,
  LENGTH_CONFIG=0, PKTLEN=5; FEC enabled; CHANSPC_M=0xF8, CHANSPC_E=2.
  Closest representable values are documented and used consistently by receiver tests.

#### Scenario: Configure the link
- **WHEN** initialization completes successfully
- **THEN** register readback matches the approved radio table and a matching
  receiver decodes the five-byte packet with valid CRC and FEC enabled.
- **AND** measured RF carrier frequency is within +/-0.5 MHz of 868.5 MHz,
  inclusive 868.0..869.0 MHz, without changing the configured frequency.
- **AND** measured RF output power is within +/-0.5 dB of the 0 dBm target
  (-0.5..+0.5 dBm), with supply, temperature and measurement point recorded.
  Frequency acceptance does not establish output-power accuracy.

### Requirement: SWR-027 - Transmit-only transaction lifecycle
The firmware SHALL send event packets without waiting for any gateway response
and return the CC1101 to sleep after local transmission completion.

- **Verification:** UT, IT, SVT
- **Acceptance criteria:** No ACK receive window, gateway-response timeout,
  or claimed pairing confirmation. Automatic packet completion, not LED expiry,
  authorizes normal radio sleep. Pair/unpair requests use the same transaction path.
- **Traceability:** UT-012, IT-013, IT-014, SVT-004, SVT-006.

#### Scenario: Gateway absent
- **WHEN** a status, pair or unpair packet is locally transmitted successfully
  but no gateway is present
- **THEN** the radio goes to sleep without entering an acknowledgement receive window.

### Requirement: SWR-028 - Startup and transmission LED timing
The firmware SHALL indicate power-on for 1000 ms and each message attempt for 200 ms
using the active-high PB0 LED.

- **Verification:** UT, IT, SVT
- **Acceptance criteria:** Independent startup/message deadlines as below;
  physical timing error is at most +/-1 ms (999..1001 ms for startup and
  199..201 ms for message indication). Software deadlines are unchanged;
  host boundaries are exact.
- **Traceability:** UT-008, IT-013, SVT-002, SVT-006.

#### Scenario: Indicate startup and message activity
- **WHEN** startup or a message attempt begins
- **THEN** startup indication is followed by quiescent operation,
  not an unsolicited startup packet. Each normal message indication starts after
  its battery sample and overlaps radio startup/transmission. Its 200 ms deadline
  is independent of TX completion.

#### Scenario: LED completes first
- **WHEN** the 200 ms interval expires before transmission finishes
- **THEN** the LED turns off without aborting transmission.

#### Scenario: Ignore startup input activity
- **WHEN** the 1000 ms startup indication is active
- **THEN** ignore reed/button activity without buffering or later replay.
  At startup completion, silently establish the current reed level as baseline
  without transmitting. A button held at power-on or startup completion must
  be released before a fresh press is recognized; that release emits no command.
  Subsequent eligible input changes use the normal 20 ms debounce.

#### Scenario: Radio completes first
- **WHEN** transmission finishes before the 200 ms interval expires
- **THEN** the radio sleeps while the LED remains on until its own deadline.

### Requirement: SWR-029 - Race-free low-power idle and wake
The production firmware SHALL enter interrupt-wakeable low-power idle when
startup or event work has completed, without losing an event at sleep entry.

- **Verification:** UT, IT, ANA, SVT
- **Acceptance criteria:** Sleep readiness and race handling satisfy the
  scenarios below; stable pressed/closed inputs do not cause interrupt storms.
- **Traceability:** UT-008, IT-013, IT-014, ANA-004, SVT-006.

#### Scenario: Evaluate sleep readiness
- **WHEN** foreground work reaches a possible sleep point
- **THEN** after startup, radio asleep and LED off precede
  quiescent MCU sleep. After a normal transaction, both TX completion and LED
  completion are required. Eligible idle-time input work and gesture/debounce
  deadlines are serviced rather than lost at sleep
  entry; busy-time input activity is discarded as specified below. A timed
  low-power wait may be used while deadlines remain.

#### Scenario: Ignore other inputs during event processing
- **WHEN** a recognized event starts battery sampling
- **THEN** enter busy state until both LED and TX complete, or bounded failure
  recovery completes. Pending-event capacity is zero. Discard other reed/button
  activity without buffering, replay, a catch-up report or changes to the active
  event. Continue GDO0, timers and peripheral completion/recovery work.
  Debounce and gesture recognition before selection of an event are not this
  busy interval; normal single/double/long classification remains possible.

#### Scenario: Re-arm inputs after busy
- **WHEN** event processing returns to idle
- **THEN** discard stale contact/gesture state and silently re-baseline the reed
  to its current level without generating a transition report. A held button
  must be released before a new press can be recognized. Busy-time activity
  cannot trigger a deferred message, including after failure recovery.

#### Scenario: Event races with sleep
- **WHEN** an eligible idle-time input interrupt arrives between the final pending-work
  check and the sleep instruction
- **THEN** its work is handled without requiring a second external edge.

#### Scenario: No events remain
- **WHEN** startup or all current event work finishes
- **THEN** the MCU and radio reach their selected sleep states, with no
  continuous active UART, SPI or input polling in production.

### Requirement: SWR-030 - Release and Debug image separation
The build SHALL produce Release (production) and Debug (validation) with identical
compiler configuration. Only Debug UART, fixed battery reporting and no sleep differ.

- **Verification:** INS, IT, ANA, SVT
- **Acceptance criteria:** Independently identified profiles obey the UART
  exclusion below and share sensor core logic.
- **Traceability:** IT-015, INS-009, ANA-004, SVT-001, SVT-006.

#### Scenario: Separate profile composition
- **WHEN** production and validation are configured
- **THEN** default firmware profile is production and contains
  no UART initialization, transmit, receive or smoke-service execution paths.
  Validation retains SVT-001 and event diagnostics. Separate output directories,
  image identities and evidence prevent flashing or measuring the wrong profile.

#### Scenario: Preserve compiler configuration and sensor behavior
- **WHEN** Release and Debug build settings are compared
- **THEN** toolchain, optimization, debug-symbol settings and other
  compiler/linker policy are identical. Only UART feature selection and its
  dependent diagnostics/smoke-service source linkage, plus selection of the
  fixed Debug versus real Release battery adapter, differ functionally;
  Debug also omits the sleep adapter and sleep branch because its UART is
  polled and it never sleeps (owner-approved 2026-12-01 to fit Flash);
  output paths and profile metadata distinguish artifacts. Sensor logic,
  radio configuration, timing and recovery policy remain shared. Production
  means Release and validation means Debug, not two additional build variants.

#### Scenario: Select a profile
- **WHEN** either profile is built
- **THEN** its artifact and build metadata identify it unambiguously, and
  building it never flashes or accesses physical equipment.

#### Scenario: Observe production
- **WHEN** production boots and processes sensor events
- **THEN** it neither emits UART bytes nor listens for UART commands.

### Requirement: SWR-031 - Validation-only event diagnostics
The validation firmware SHALL emit one UART diagnostic per radio message attempt
containing the identical five-byte payload and the event that caused it.

- **Verification:** UT, IT, SVT
- **Acceptance criteria:** Exact format and byte/event correlation below;
  diagnostics cannot be interpreted as TEST results or delivery confirmations.
- **Traceability:** UT-013, IT-016, SVT-004, SVT-001.

#### Scenario: Emit an event diagnostic
- **WHEN** validation attempts a message
- **THEN** at 115200 baud, 8-N-1, PC5 TX/PC6 RX, emit
  LOG:TX:<10 uppercase hexadecimal digits>:EVENT=<cause> followed by LF.
  Causes are REED_OPEN, REED_CLOSED, SINGLE_PRESS, DOUBLE_PRESS, LONG_PRESS.
  Diagnostic data and radio FIFO bytes come from the same immutable packet.
  LOG lines are not TEST results or delivery confirmations. UART completion is
  observed before stopping its clock; failure follows the bounded adapter contract.

#### Scenario: Correlate radio and UART
- **WHEN** a validation event requests a radio packet
- **THEN** its logged bytes exactly match the attempted radio payload, with
  the correct cause even when command and reed state match another event type.

### Requirement: SWR-032 - Bounded peripheral-failure recovery
The sensor firmware SHALL bound waits for ADC readiness, radio readiness and
radio completion and leave a recoverable low-power state after failure.

- **Verification:** UT, IT, ANA, SVT
- **Acceptance criteria:** Explicit non-renewable deadlines and bounded safe
  recovery as below; faults cannot be reported as successful transmissions.
- **Traceability:** UT-012, IT-013, IT-014, ANA-004, SVT-007.

#### Scenario: Recover from a peripheral fault
- **WHEN** a peripheral wait fails
- **THEN** each wait has an explicit non-renewable deadline;
  no absent radio, stuck MISO or missing GDO0 completion can keep the MCU awake
  forever. Recovery turns LED off after its indication interval, attempts bounded
  radio shutdown/reset, preserves GPIO safety and allows later input events.
  Validation reports failure separately from ordinary TX logs and TEST:PASS.
  Firmware does not claim successful physical radio sleep when the device is unresponsive.

#### Scenario: Radio completion never arrives
- **WHEN** an attempted transaction fails to complete before its deadline
- **THEN** bounded error recovery replaces the normal completion path, does
  not report delivery success, and does not become an infinite active wait.

#### Scenario: Apply selected operation timeouts
- **WHEN** ADC conversion, SPI transfer or TX completion is awaited
- **THEN** use non-renewable timeout values of 10 ms, 10 ms and 300 ms,
  respectively. ADC timing starts at measurement preparation, including
  internal-reference startup, and ends when a valid result is available.
  SPI timing starts with the complete transfer after radio readiness and ends
  when the last byte finishes; it is not a per-byte timeout. TX timing starts
  when STX is issued and ends at confirmed local packet completion.
  The separate radio SO/MISO-ready wait has a 10 ms non-renewable timeout
  from beginning the readiness wait during wake/reset until SO/MISO indicates
  ready. Repeated polls do not restart any deadline.
  During failure cleanup, the remaining total shutdown budget also caps this wait.
- **AND** physical deadline timing error is at most +/-1 ms, including the
  total shutdown budget. This does not change software timeout values,
  their start/end definitions or exact host checks.

#### Scenario: Bound total failure shutdown
- **WHEN** a peripheral failure is detected
- **THEN** allow at most 100 ms for all shutdown/reset cleanup attempts together.
  Nested waits and repeated status reads do not restart or extend that budget.
  At expiry, stop cleanup attempts, release CSn and preserve GPIO safety without
  claiming an unresponsive radio is physically asleep. LED indication retains
  its independent deadline; idle/re-arming also waits for that work to finish.

#### Scenario: Never retransmit automatically
- **WHEN** an event fails or its transmission outcome is uncertain
- **THEN** discard the failed event without automatic retransmission, including
  after cleanup, reset or removal of the fault. Only a newly accepted event
  may cause another transmission; an ADC failure produces no radio packet.
