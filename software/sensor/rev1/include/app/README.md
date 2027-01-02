# Sensor lifecycle API

sensor.h owns the portable startup/event lifecycle. The composition initializes
board GPIO and starts radio initialization separately, then calls sensor_init
once with the boot-derived identity and current tick. sensor_poll consumes an
atomic platform snapshot. radio_finished means radio initialization, the active
TX, or bounded failure cleanup has fully ended; a raw GDO level or fault
detection alone is not completion. The composition services radio/timer work
on every iteration, including while contact processing is busy. Completion
must remain latched until the next attempt. An error completion does not claim
that an unresponsive radio is physically asleep.

SENSOR_SEND_PACKET is a one-shot action after battery acquisition/encoding and
LED activation. The composition starts the radio from the state-owned packet
and resets its completion latch before the next poll. Packet and cause remain
immutable until a later accepted event. SENSOR_BATTERY_ERROR sends no packet.
Release uses fresh ADC sampling; Debug supplies fixed packet level 12 (3.0 V)
without ADC activity. The Release ADC adapter is disabled on every completion/error path. sensor_timed
chooses timed Wait versus untimed Halt; the composition must pass its observed
snapshot to platform_sensor_sleep for the final atomic pending-work check.
Rearm snapshots baseline inputs without deleting subsequent interrupts.

The lifecycle is currently tested with injected radio completion. The portable
CC1101 protocol is independently covered by UT-012; end-to-end composition and
target sleep/ADC/SPI adapters remain separate tasks.

## Radio API

radio_init starts asynchronous reset/configuration without transmitting.
radio_poll consumes the current atomic snapshot on every foreground iteration;
PENDING includes bounded fault cleanup. DONE or ERROR stays latched until a new
radio_start. radio_start copies exactly five immutable payload bytes and rejects
an active transaction. Only the composition's newly accepted event may call it;
the radio never retries a payload automatically. The caller must pass a valid
five-byte packet from packet_encode and retain the Radio object for SPI buffers.

Completion requires fresh GDO rise/fall counters with GDO low, stable IDLE and
empty/non-underflow TX FIFO, followed by SPWD and CSn release. No ACK/RX command
exists. On failure, cleanup resets/reconfigures without resending; all attempts
share the original 100 ms budget. At expiry ERROR is returned and CSn released.
asleep records successful shutdown commands, not measured physical sleep of a
faulty device. Polling has no wait loops and never owns the LED deadline.

The composition must keep timed work active during radio PENDING and schedule
polls at least once each active millisecond. Platform operations must return
promptly and honor cancellation; host tests do not establish ISR/adapter timing.
Configuration and remaining physical checks are documented in
tests/radio-configuration.md.
# Application interfaces

Public portable C APIs belong here; implementation-private details stay in
`src/app/`. Use standard fixed-width types rather than assuming host and STM8
integers have identical widths. Callers must initialize state before use.
# Sensor application step

sensor_app.h composes the sensor lifecycle and radio. Each sensor_app_step
snapshots inputs, services the radio, applies sensor_poll (radio PENDING is
unfinished; DONE or ERROR is finished), starts a packet on SENSOR_SEND_PACKET and
then, when allowed, offers a sleep. Radio SPI transfers and ready waits
(RADIO_POLL) are polled without sleeping. Other radio work or sensor deadlines
request a timed Wait; Halt is requested only with no deadline. The adapter
refuses with false if any input generation, EXTI flag or (timed) tick changed since
the snapshot, so the caller re-snapshots. The validation profile passes
may_sleep=false because its UART is polled.
