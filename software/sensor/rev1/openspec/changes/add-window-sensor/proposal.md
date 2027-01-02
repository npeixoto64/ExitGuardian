# Change Proposal: add-window-sensor

## Problem / Motivation

The current image runs a demonstration counter and polls a UART smoke-test service.
It does not operate the populated CR2032 window-sensor board or enter an
event-driven low-power state. Add the agreed sensor behavior while retaining
the existing test infrastructure in an explicitly separate validation image.

## Scope
### In scope

- STM8L051F3P6 board initialization: active-high PB0 LED, PB1 CC1101 GDO0,
  PA2 normally-open grounded reed contact with external 2.2 Mohm pull-up and
  1 nF capacitor, PA3 grounded button with internal pull-up, and SPI1 on
  PB4 CSn, PB5 SCLK, PB6 MOSI, PB7 MISO. PB2/PB3/PC0/PC1/PC4/PD0 remain
  inputs without pull-ups because they are grounded.
- Interrupt-driven reed, button and radio events. Apply independent 20 ms
  stable-level debounce to both reed opening and closing. Restart the interval
  on every edge; report only a change from the last accepted state. The
  2.2 Mohm / 1 nF RC network does not replace software debounce.
- Button debounce remains 20 ms; single press reports status, double
  press pairs, and a 2 s long press unpairs. Double-press interval is 400 ms
  from debounced first release to debounced second press.
- Pair is requested on the second short release. A second press held for
  2 s requests only unpair, with no pair or constituent single status.
  A third press during busy is ignored; a fresh press after returning to idle
  starts a new gesture under the release-before-rearm rule.
- Power-on LED for 1 s, with no unsolicited startup radio report; normal
  per-message LED for 200 ms. Radio sleeps on completion; MCU sleeps only
  after both indication and transmission finish and no work remains.
- Ignore reed/button activity during the 1 s startup indication. At its end,
  silently establish the current reed state; a button held at power-on or
  startup completion must be released before a new press is recognized.
- Zero pending-event capacity: once a recognized event begins battery sampling,
  ignore other reed/button activity until LED/TX completion or bounded failure
  recovery. No buffering, replay or catch-up status report. GDO0 and timer work
  still completes the active event. Re-baseline the reed silently on returning
  to idle; a held button must be released before another press is recognized.
- Five-byte fixed packet: big-endian CRC-32/ISO-HDLC of the full factory UID
  (12 bytes at 0x4865..0x4870, supplied by the board owner) in bytes 0..3,
  calculated each boot and held in RAM; byte 4 contains command
  in bits 7..6 (status=00, pair=01, unpair=10), reed in bits 5..4
  (open=01, closed=10), battery in bits 3..0. No nonvolatile ID write.
- Release battery sampled before each message with LED off and radio asleep;
  measure nominal 1.224 V VREFINT against VDD using the ADC in 12-bit mode,
  calculating VDD = (1.224 V x 4095) / ADCVREFINT; reject zero/invalid samples.
  0.1 V quantization from 1.8 to 3.3 V, nearest rounding and endpoint clamping.
  Per owner request on 2026-12-01, Debug does not measure battery voltage and
  reports a fixed 3.0 V packet level (code 12), not a physical reading.
- CC1101: 26 MHz crystal, nominal 868.5 MHz, channel 0, GFSK, 1.25 kBaud,
  approximately 102 kHz RX bandwidth, 20.63 kHz deviation, 0 dBm,
  sync 0xD391 repeated with SYNC_MODE=3, eight preamble bytes, whitening,
  CRC and FEC enabled, fixed length five, spacing M=0xF8/E=2.
- Transmit-only commands without gateway acknowledgement or receive windows.
  Pair/unpair are requests to the gateway, not locally confirmed states.
- No automatic retransmission. ADC conversion timeout is 10 ms, SPI transfer
  timeout is 10 ms and TX completion timeout is 300 ms. Failure shutdown has
  a total non-renewable 100 ms budget from failure detection; do not resend the
  failed event. LED indication keeps its independent deadline. Radio-ready
  (SO/MISO) timeout is 10 ms, separate from the SPI transfer timeout.
  ADC timing starts with measurement preparation, including reference startup,
  and ends with a valid result. SPI timing spans the complete transfer after
  readiness through the last byte, not each byte individually. TX timing runs
  from issuing STX through confirmed local completion. Radio-ready timing spans
  the readiness wait until SO/MISO indicates ready. Polling renews no deadline.
- Exactly two firmware builds: Release (production) and Debug (validation).
  Compiler configuration is identical, including optimization and debug-symbol
  settings; functional differences are UART support and fixed battery reporting
  in Debug, versus real ADC measurement in Release.
  Release has no UART initialization, output, or receive service. Debug retains
  the UART SVT-001 service and emits the same radio payload plus the causative
  gesture/reed transition. Sensor behavior is otherwise shared. Production and
  validation below denote these two builds, not additional configurations.
- Host unit/integration tests, target-only build/link checks, separately
  authorized hardware tests, and requirement-to-evidence traceability.

### Out of scope

- Gateway implementation, confirmed pairing, persistent pairing state, ACKs,
  periodic heartbeat, over-the-air updates, encryption, or replay protection.
- Changes to the board, automatic flashing, automatic target access, or claims
  of regulatory compliance, battery lifetime, or power consumption from host tests.
- Implementation during this proposal workflow. Existing source and main specs
  are unchanged; all files here are planning artifacts.

## Affected requirements

| Requirement ID | Summary | Change type |
|---|---|---|
| SWR-001..009 | Ownership, builds, isolation, tests and evidence remain required | Retained |
| SWR-011 | Scope UART smoke service to the validation profile | Modified |
| SWR-012..013 | Vendor provenance and driver availability | Retained |
| SWR-014 | Scope vendor-backed UART adapter to validation | Modified |
| SWR-015..017 | Baud correctness, UART adapter bounds and RAM execution support | Retained |
| SWR-018 | Electrically safe sensor-board initialization | New |
| SWR-019 | Interrupt-driven external event capture | New |
| SWR-020 | Stable-input debounce | New |
| SWR-021 | Status report on each accepted reed transition | New |
| SWR-022 | Exclusive button gesture classification | New |
| SWR-023 | Deterministic volatile device identity | New |
| SWR-024 | Five-byte wire encoding | New |
| SWR-025 | Pre-transmission battery measurement and quantization | New |
| SWR-026 | Compatible radio configuration | New |
| SWR-027 | Transmit-only transaction lifecycle | New |
| SWR-028 | Startup and transmission LED timing | New |
| SWR-029 | Race-free low-power idle and wake | New |
| SWR-030 | Production/validation image separation | New |
| SWR-031 | Validation-only event diagnostics | New |
| SWR-032 | Bounded peripheral-failure recovery | New |

SWR-010 remains retired and is not reused. New verification IDs start after
the existing UT-005, IT-012, SVT-001, INS-007 and ANA-003 inventories.

## Risks and constraints

- Hardware: ADC reference availability, UID range, interrupt routing and chosen
  timer retention must be checked against the selected device, not a larger
  STM8L family member. CC1101 errata must guide status reads and TX completion.
- Timing: calculated airtime is about 179 ms, not including calibration/startup.
  LED expiration is not a TX timeout. Contact activity can arrive during TX or
  gesture recognition. Busy-time contact activity is deliberately ignored;
  eligible idle-time input work must not be lost at sleep entry. A window
  change during busy may remain unreported until a later eligible event.
- RAM/Flash: 8 KiB Flash, 1 KiB RAM with the existing upper 256-byte stack
  reservation. Both images must fit independently; use bounded state, no heap,
  no printf dependency, and a small CRC implementation. Measure stack under
  interrupts; map totals alone do not prove stack safety.
- Power: CR2032 plus 100 uF near CC1101. Typical reference-board TX current at
  0 dBm is about 16.8 mA; LED adds load. ESR, temperature, cell depletion,
  grounded reed current and input leakage affect performance. Capacitor presence
  does not establish adequate voltage margin. No numerical sleep-current target
  or lifetime guarantee has been agreed; characterize and report, do not invent one.
- Compatibility: no UART in production; existing smoke behavior remains in
  validation. Validation diagnostics must never masquerade as TEST responses.
  A 32-bit UID hash is stable but collision-prone and unauthenticated.
- Owner-approved physical acceptance limits (2026-12-01): ADC-derived supply
  voltage error at most +/-0.05 V before packet quantization, physical timing
  error at most +/-1 ms, and RF carrier frequency within +/-0.5 MHz of
  868.5 MHz (868.0..869.0 MHz). Software deadlines and exact host-test
  boundaries are unchanged. These limits are acceptance criteria, not results.
- R3 is resolved: on 2026-12-01 the owner approved RF output power within
  +/-0.5 dB of the 0 dBm target. No supply, temperature or measurement point
  was specified; each result records them. Frequency tolerance does not
  establish power accuracy. The register table was also approved that day.

### Identity-source clarification

On 2026-11-30 the board owner specified the factory ID at 0x4865 with a
12-byte length: inclusive addresses 0x4865..0x4870. This resolves the planning
input for SWR-023. Hash exactly those bytes in ascending address order; do not
use the previously considered 0x4926 address or substitute EEPROM provisioning.
The address is owner-supplied, not independently established by the earlier
DS9178/RM0031 extraction. INS-008 and SVT-004 will retain that provenance and
verify read extent, repeatability and host/target hash agreement. Those tests
do not prove global factory uniqueness. No Flash, option-byte or EEPROM writes
are needed or authorized for identity generation. On 2026-12-01 the owner stated
the range was tested on the MCU and asked that it be trusted; no capture is
retained in this repository.

## Definition of done

- [ ] Requirement deltas reviewed
- [ ] Design reviewed, including outstanding behavioral review points
- [ ] Test plan reviewed
- [ ] Implementation complete
- [ ] Unit tests executed
- [ ] Applicable integration tests executed
- [ ] Applicable target validation tests executed
- [ ] Traceability and evidence updated