# Platform boundary

Declare narrow hardware-facing functions using portable C types here. The
firmware and host tests provide different implementations at link time. Never
expose memory-mapped addresses or compiler-specific qualifiers through this API.

## Sensor contracts

sensor.h owns the fixed-size sensor interface (SWR-018/019/023/025/029).
Snapshots atomically capture the active-work millisecond tick, contact levels,
last-edge times/generations and both GDO edge counters. Every contact edge
increments its generation even if the foreground sampled the same level twice.
Rearm returns an atomic baseline; it must not erase a later interrupt. Portable
logic discards old gesture/debounce state and requires held-button release.

Sleep atomically compares the observed generations (and tick for timed Wait)
against pending work before sleeping; false means retry foreground work. Timed
Wait keeps the tick running; untimed Halt is requested only with no deadlines.
The target implementation must restore clocks and prove its atomic instruction
sequence separately. Host fake assertions cannot establish MCU atomicity.

UID reads accept indices 0..11 only, mapped by the target to the owner-provided
0x4865..0x4870 range. LED is active high. CSn selection is separate from the
SO-ready sample and complete SPI transfer, preserving separate timeout origins.
Release battery start includes reference preparation; poll returns a raw ADC code
only on DONE. Debug selects src/platform/debug/sensor_battery.c instead: no ADC
activity, immediate synthetic code 1671 (2999 mV -> fixed packet level 12 / 3.0 V).
Start/cancel ownership is retained, but this is not a measured voltage or an ADC
timing test. SPI start retains the supplied buffers until DONE/ERROR/cancel; callers
keep them valid, with transmit bytes immutable. Transfers are 1..48 bytes.
Polling is nonblocking, with no delay loop; target ADC and complete SPI work
use non-renewable 10 ms deadlines from start. Callers may cancel sooner to
honor the total cleanup budget. Cancellation disables the operation and releases
buffer ownership; radio CSn release is explicit. No operation retransmits.

platform_radio_reset_pins(true) disables SPI ownership and sets SCLK high and
MOSI low without changing CSn. false restores mode-0 SPI ownership without
clocking a command. Both operations are nonblocking; CSn remains explicitly
owned by the protocol. Reset phases wait two millisecond tick increments so
the physical minimum is at least one full tick despite sampling quantization,
comfortably above the CC1101 40 us minimum. Target inspection must verify the
pin transitions and clock assumptions before hardware use.

tests/support/fake_sensor.c implements these link symbols on the host and
records bounded timestamped actions. Scripted pending/error results deliberately
allow caller timeout tests; they are not proof of target adapter deadlines.

## STM8 board and event adapters

sensor_board.c owns GPIO/SPI setup and sensor_events.c owns EXTI1/2/3 and TIM4.
The final main translation unit must include the target-private sensor_events.h
so SDCC emits the vectors (the link-only probe does this now). Board init runs
before UART init in Debug and preserves the incoming interrupt mask. Final
composition is responsible for enabling interrupts after state initialization.

Production PC5/PC6 are owner-confirmed unconnected and driven low as slow
push-pull GPIO with USART1 clock off. They must not be externally driven in
this configuration. Debug uses the existing UART adapter instead.

TIM4 uses HSI/div1, prescaler 128, ARR 124. EXTI wake restores HSI/div1 before
restarting the timer; no ISR polls readiness or performs SPI/UART. Edge state
and the 32-bit tick are volatile; snapshots and contact rearm save CC, mask
interrupts, copy all 23 bytes and restore the original CC. Contact flags are
cleared before sampling, never after the baseline copy, so subsequent edges
remain pending. All relevant interrupt priorities retain their reset level
(no nesting among these handlers); do not change priorities without review.

stm8_events_pause/resume are target-private operations for the forthcoming
sleep path and require interrupt exclusion by their caller outside ISR/init.
The timer is stopped only when no timed work remains; elapsed tick time is
unsigned modulo 2^32 and deliberately pauses in Halt. The current probe calls
these operations for linkage only. Race-free sleep entry is still task 4.5;
code inspection and native fakes do not prove physical timing or stack depth.