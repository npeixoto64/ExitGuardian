# Tasks: add-window-sensor

Implementation started by explicit user request on 2026-12-01. Checkboxes track
completed implementation slices, not overall target qualification. Review gate R3
is resolved; it is not permission to choose new externally
visible behavior without confirmation. On 2026-12-01 the owner approved ADC
voltage error +/-0.05 V before packet quantization, physical timing error
+/-1 ms, carrier-frequency error +/-0.5 MHz around 868.5 MHz and RF output
power +/-0.5 dB around 0 dBm. These limits
do not change software deadlines or exact host-test boundaries and are not
evidence of implementation or physical verification.
Work in dependency order; record commands/results after each meaningful slice.

Production denotes Release and validation denotes Debug throughout these tasks.
They share compiler configuration. The owner requested fixed Debug battery
reporting on 2026-12-01: code 12 (3.0 V), with no ADC measurement. This, UART
support and Debug never sleeping (sleep code omitted from Debug, owner-approved
2026-12-01 to fit Flash) are the only functional differences; Release sampling is
unchanged.

## 1. Requirements and design review

- [x] 1.1 Verify implementation against resolved R1: zero pending events, ignore reed/button activity from battery sampling through LED/TX completion or bounded recovery, no replay/catch-up, silent reed re-baselining and release-before-rearm for a held button; retain GDO0/timer servicing. (SWR-021, SWR-022, SWR-029; Tests: UT-008, IT-013)
- [x] 1.2 Verify implementation against resolved R2: pair on second short release, unpair only for a second long hold, third press ignored during busy or treated as a new gesture when freshly pressed in idle; ignore startup inputs, silently baseline the reed at startup completion and require release of a held button before a fresh press. (SWR-022, SWR-028, SWR-029; Tests: UT-007, UT-008, IT-013, SVT-002, SVT-003)
- [x] 1.3 Finish R3: the owner approved RF output power within +/-0.5 dB of the 0 dBm target on 2026-12-01, with supply, temperature and measurement point recorded per result. ADC voltage error +/-0.05 V before packet quantization, physical timing error +/-1 ms and carrier-frequency error +/-0.5 MHz around 868.5 MHz (868.0..869.0 MHz) were approved the same day; frequency acceptance does not establish power accuracy. Retain approved non-renewable timers: ADC 10 ms from measurement preparation including reference startup to valid result; SPI 10 ms from complete-transfer start after readiness through its last byte; radio SO-ready 10 ms from readiness-wait start to ready; TX 300 ms from issuing STX to confirmed local completion; shutdown 100 ms from failure detection to cleanup completion. No automatic retransmission. Software deadlines and exact host-test boundaries remain unchanged. (SWR-025, SWR-026, SWR-028, SWR-032; Tests: ANA-004, ANA-005, SVT-004, SVT-005, SVT-007)
- [x] 1.4 Review board pin safety, production PC5/PC6 idle bias, owner-provided 12-byte UID at 0x4865..0x4870, full radio table and evidence boundaries; approve the design and test plan without claiming target verification. (SWR-018, SWR-019, SWR-023, SWR-026, SWR-030; Tests: INS-008, INS-009, ANA-005)

## 2. Profiles, interfaces and early resource gate

- [x] 2.1 Define Release (production) and Debug (validation) with identical compiler configuration, including optimization and debug-symbol settings; select UART dependencies and the owner-approved fixed Debug versus real Release battery adapter. Keep firmware as Release default and add isolated firmware-debug preset/output; retain host isolation and all applicable driver compilation. Compare settings with IT-015 to reject implicit build-type flag differences. (SWR-002, SWR-003, SWR-011, SWR-013, SWR-014, SWR-030; Tests: IT-001, IT-002, IT-011, IT-015)
- [x] 2.2 Introduce minimal standard-C platform contracts and link-time fakes for inputs/time, UID, battery, LED, SPI and sleep; keep MMIO and ISR declarations target-only. (SWR-001, SWR-003, SWR-018, SWR-019, SWR-025, SWR-029; Tests: INS-001, IT-013, IT-014)
- [x] 2.3 Build an early target-only adapter/link probe for required ADC/SPI/timer/EXTI and validation UART dependencies; check both projected profiles against 8 KiB Flash, static RAM below 0x0300 and the 256-byte stack reservation. Stop for design review if whole-driver-object linkage will not fit; do not silently drop features or rewrite vendor drivers. (SWR-002, SWR-013, SWR-030; Tests: IT-001, IT-014, IT-015, ANA-001, ANA-004)

## 3. Portable behavior and focused unit tests

- [x] 3.1 Implement per-boot bitwise CRC-32/ISO-HDLC and the read-only UID adapter for exactly 0x4865..0x4870; add standard/12-byte/oracle/range tests and execute UT-009. No EEPROM, Flash or option-byte write path. (SWR-023; Tests: UT-009, INS-008, IT-014)
- [x] 3.2 Implement validated five-byte big-endian packet serialization and integer battery quantization; add exhaustive valid field combinations, invalid inputs, rounding/clamp and overflow tests; execute UT-010/011. (SWR-024, SWR-025; Tests: UT-010, UT-011)
- [x] 3.3 Implement independent 20 ms stable-input debounce; add bounce, generation-change, simultaneous-input and tick-wrap tests; execute UT-006. (SWR-020; Tests: UT-006)
- [x] 3.4 Implement button recognition using approved R2 rules, 400 ms double window and 2000 ms hold; add exact boundaries and exclusive-command cases; execute UT-007. (SWR-022; Tests: UT-007)
- [x] 3.5 Implement sensor startup, idle-time both-edge reed reporting, zero-queue busy discard/re-arm and separate LED/TX completion. Apply owner-approved button-first arbitration when a recognized button command and reed transition are eligible in the same idle processing cycle: include the newly accepted reed state in the button packet, with no separate reed-status packet, queue or replay; do not preempt or mutate an already active event. Add startup, busy/re-arm boundary, simultaneous-event (each command and both reed directions), unfinished-gesture, non-preemption, no-replay, battery sequencing and sleep-race tests; execute UT-008. (SWR-021, SWR-022, SWR-025, SWR-028, SWR-029; Tests: UT-008, IT-013)
- [x] 3.6 Implement the CC1101 configuration/transaction state machine with full-packet FIFO load, GDO event association, stable status reads and approved error recovery; add and execute UT-012. (SWR-026, SWR-027, SWR-032; Tests: UT-012, ANA-005)

## 4. Target adapters and composition

- [x] 4.1 Implement board GPIO and SPI1 setup using selected-device definitions and existing driver conventions; preload CSn/LED safely and preserve grounded inputs, PA0/PA1 and reed/button biases. Run focused target build and pin inspection. (SWR-018, SWR-026; Tests: IT-014, INS-008)
- [x] 4.2 Implement PA2/PA3 both-edge and PB1 GDO0 interrupt handlers plus TIM4 active-work timing; keep ISRs bounded, snapshot state atomically and restore clocks on wake. Inspect vector table, generated ISR instructions and tick wrap handling. (SWR-019, SWR-020, SWR-029; Tests: IT-014, ANA-004)
- [x] 4.3 Implement Release bounded 12-bit ADC/internal-reference measurement with verified routing/sample/startup timing and VDD_mV = (1224 x 4095) / ADCVREFINT using 32-bit intermediates and zero/out-of-range rejection; disable ADC/buffer after sampling and honor LED-off/radio-asleep ordering. Debug substitutes the owner-approved fixed 3.0 V packet level without ADC activity. Execute arithmetic and composition checks. (SWR-025, SWR-032; Tests: UT-011, IT-013, ANA-004)
- [x] 4.4 Integrate SPI ready/transfer deadlines, GDO completion and the 100 ms total failure reset/shutdown budget; prevent nested waits from extending cleanup and never automatically retransmit. Inspect abort and status-read errata handling and execute protocol/adapter checks, including recovery while the independent LED deadline remains active. (SWR-026, SWR-027, SWR-032; Tests: UT-012, IT-013, IT-014, ANA-005)
- [x] 4.5 Compose production sensor main and implement race-free Wait/Halt transitions with no UART source linkage; inspect check-and-sleep/re-arm instructions and prove eligible idle-time work is preserved while busy-time contact activity is discarded. Execute full portable composition and profile checks. (SWR-021, SWR-022, SWR-027..030; Tests: UT-008, IT-013, IT-014, IT-015, ANA-004)

## 5. Validation image and integration tests

- [x] 5.1 Add bounded validation-only payload/cause formatting using the same immutable bytes as radio; retain vendor UART and smoke protocol without changing SWR-015/016 behavior. Execute UT-013 and IT-016. (SWR-011, SWR-014, SWR-015, SWR-016, SWR-031; Tests: UT-004, UT-005, UT-013, IT-010, IT-016)
- [x] 5.2 Make image identity and validation preflight profile-aware; known production firmware yields NOT RUN before serial traffic; update build/flash documentation and editor task selection without adding auto-flash dependencies. Execute IT-015 and existing prerequisite/evidence negatives. (SWR-003, SWR-008, SWR-009, SWR-030; Tests: IT-002, IT-007, IT-008, IT-015, INS-009)
- [x] 5.3 Add and execute end-to-end event composition tests, including zero-queue busy discard/re-arm, approved mixed-gesture/failure cases, no-ACK behavior, immutable packet diagnostics and sleep-race injections. (SWR-020..022, SWR-024..029, SWR-031, SWR-032; Tests: IT-013, IT-016)
- [x] 5.4 Register new tests with labels, timeouts and discovery checks; run complete unit and host integration suites, including controlled failure propagation. Record new results without copying historical PASS statuses. (SWR-004, SWR-005, SWR-006, SWR-007; Tests: UT-001..013, IT-003..008, IT-010, IT-013, IT-016)
- [x] 5.5 Build production and validation in both orders with native builds, inspect final maps and vectors, and execute driver provenance/completeness and RAM link-only regressions. Record stack analysis and outstanding measured high-water work separately. (SWR-002, SWR-003, SWR-012, SWR-013, SWR-017, SWR-030; Tests: IT-001, IT-002, IT-011, IT-012, IT-014, IT-015, ANA-001..005)

## 6. Target validation and measurement

- [x] 6.1 Implement profile-aware stimulus/observation evidence support for SVT-002..007 without inventing target PASS replies or enabling production UART; validate parser/deadline/prerequisite/evidence failures on host. (SWR-006..009, SWR-030, SWR-031; Tests: IT-005..008, IT-015, IT-016, SVT-002..007)
- [x] 6.2 Obtain separate hardware/flash authorization, confirm electrical levels and equipment, record profile/hash and flash the validation image explicitly; run SVT-001 and retain transcript and any failed preflight attempts. Missing prerequisites remain NOT RUN. (SWR-008, SWR-009, SWR-011, SWR-014, SWR-030; Tests: INS-002, SVT-001)
- [ ] 6.3 Execute validation event/gesture/UID/radio checks with a matching receiver and approved fault fixtures; compare read-only 12-byte UID to independent host CRC and packet ID over power cycles. (SWR-019..027, SWR-031, SWR-032; Tests: SVT-003, SVT-004, SVT-007)
- [ ] 6.4 Separately authorize and explicitly flash the production image; run startup/pin safety, gestures, both reed transitions and packet checks without UART; retain profile/hash and external captures. (SWR-018..024, SWR-026..030; Tests: SVT-002, SVT-003, SVT-004, SVT-006)
- [ ] 6.5 Measure ADC accuracy/sequence, LED timing, sleep and wake, supply droop and pulse energy using approved limits and safe power fixtures; report missing cold/depleted-cell, RF-power or current equipment as NOT RUN rather than substituting validation-image results. (SWR-025..030; Tests: SVT-004, SVT-005, SVT-006, ANA-004, ANA-005)
- [ ] 6.6 Measure or instrument worst-case interrupt/foreground stack depth with a separately identified fixture and reconcile it with production static analysis; never claim map fit alone establishes stack high-water safety. (SWR-002, SWR-019, SWR-029; Tests: IT-014, ANA-004, SVT-006)

## 7. Regression and completion

- [x] 7.1 Complete applicable source/board/profile inspections, review remaining unchanged foundation and driver regressions, and preserve retired SWR-010/IT-009 IDs. (SWR-001..009, SWR-011..032; Tests: INS-001..009, UT-001..013, IT-001..008, IT-010..016, ANA-001..005, SVT-001..007)
- [x] 7.2 Update README, hardware/profile documentation, tests/traceability.md and tests/verification.md with ownership, exact commands, hashes, per-profile results and remaining NOT RUN/BLOCKED cases; do not claim regulatory certification or battery lifetime. (SWR-001, SWR-008, SWR-009, SWR-030; Tests: INS-001, INS-002, INS-003, INS-009)
- [x] 7.3 Review implemented behavior against approved deltas and R1..R3 resolutions, retain raw evidence and report all residual risks; archive only after a separate explicit request and satisfied project gates. (SWR-009, SWR-018..032; Tests: INS-003, INS-008, INS-009, SVT-002..007)