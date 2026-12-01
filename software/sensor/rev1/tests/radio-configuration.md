# CC1101 configuration worksheet

Task 3.6 implements the portable protocol in src/app/radio.c. This worksheet
supports ANA-005; it is not overall board approval or measured RF evidence.
Sources: supplied CC1101.pdf (SWRS061I), sections 10, 19.1.2 and 29;
CC1101_errata.pdf (SWRZ020E), pages 4..6 and 10. Board: 26 MHz crystal.

## Complete register image

| Addresses | Registers | Values, ascending address order |
|---|---|---|
| 00..03 | IOCFG2/1/0, FIFOTHR | 2E 2E 06 47 |
| 04..0A | SYNC1/0, PKTLEN, PKTCTRL1/0, ADDR, CHANNR | D3 91 05 00 44 00 00 |
| 0B..0F | FSCTRL1/0, FREQ2/1/0 | 06 00 21 67 62 |
| 10..15 | MDMCFG4/3/2/1/0, DEVIATN | C5 93 13 C2 F8 35 |
| 16..18 | MCSM2/1/0 | 07 00 18 |
| 19..1D | FOCCFG, BSCFG, AGCCTRL2/1/0 | 16 6C 43 40 91 |
| 1E..20 | WOREVT1/0, WORCTRL | 87 6B FB |
| 21..26 | FREND1/0, FSCAL3/2/1/0 | 56 10 E9 2A 00 1F |
| 27..28 | RCCTRL1/0 | 41 00 |
| 29..2B | FSTEST, PTEST, AGCTEST | 59 7F 3F, reset values, never written |
| 2C..2E | TEST2/1/0 | 81 35 09 |
| 3E index 0 | PATABLE | 50 |

Registers 00..28 are written in one burst; 2C..2E in a separate burst.
Readback checks all 47 configuration bytes before calibration and the PA entry.
Never burst-write through the FSTEST/AGCTEST addresses: the datasheet forbids it.
Unused GDO outputs are high impedance; GDO0 reports sync assertion/end deassertion.
MDMCFG2=13 selects GFSK and SYNC_MODE=3, with DC filter enabled and Manchester
disabled. Address filtering, appended RX status and CRC autoflush are disabled;
there is no receiver path. FSCTRL0 is zero (no added frequency offset).

MCSM0=18 enables calibration on IDLE-to-TX with the reset oscillator timeout;
XOSC_FORCE_ON is clear. MCSM1=00 disables CCA gating and returns TX to IDLE.
Calibration values are initial settings; FSCAL results can change during TX
calibration and are not compared to the initial image afterward. RX-only AGC,
FOC and bit-sync settings cannot establish receiver compatibility for another
device. WOR is never strobed and its RC oscillator stays powered down.

FIFOTHR.ADC_RETENTION=1 selects the 81/35 analog settings after sleep. TEST
registers lose their programmed values in sleep; wake restores 81/35/09 before
FIFO/STX. Datasheet wake readback can show reset 88/31 for TEST2/1 despite the
retained analog selection, so initialization readback is not reused after sleep.
PATABLE index zero is retained and FREND0 selects only it. The PA value is TI's
868 MHz reference-board 0 dBm setting, not a measured board output guarantee.
The ancillary calibration/test settings still require board-level ANA-005 review
and RF qualification; no SmartRF export or physical result is claimed here.

## Derived values and protocol

- Frequency: 26 MHz * 0x216762 / 65536 = 868.499817 MHz.
- Data rate: 26 MHz * (256 + 0x93) * 2^5 / 2^28 = 1249.074936 baud.
- Channel bandwidth: 26 MHz / (8 * 4 * 2^3) = 101.5625 kHz.
- Deviation: 26 MHz * (8 + 5) * 2^3 / 2^17 = 20.629883 kHz.
- Spacing: 26 MHz * (256 + 0xF8) * 2^2 / 2^18 = 199.951172 kHz.
- FEC: five payload + two CRC + one termination byte becomes 16 coded bytes;
  eight preamble + four repeated-sync bytes gives 224 bits, about 179.33 ms.

SPI is mode 0, MSB first, with software CSn. The target adapter must select a
datasheet-compliant clock and setup/hold times; the portable module cannot
establish electrical timing. Reset preamble drives SCLK high/MOSI low, pulses
CSn with quantization-safe delays, waits for SO, sends SRES and waits for SO again.
Full FIFO precedes STX. Status-byte STATE/FIFO fields are ignored. MARCSTATE and
TXBYTES each require matching consecutive reads under the original operation
budget. Read instability cannot renew TX or recovery deadlines.

Approved 10 ms ready/whole-transfer, 300 ms STX-to-confirmation and 100 ms total
failure cleanup budgets are independent and wrap-safe. Pre-TX stable-status
checking is also bounded to 10 ms. At 300 ms an already issued status read may
confirm completion; otherwise recovery begins. SPWD follows verified IDLE/empty
FIFO and releases CSn. LED expiry never aborts TX. Fault cleanup uses SRES and
reconfiguration, not a FIFO flush alone, before another accepted event; this
avoids reusing potentially damaged modulator state after an uncertain abort.
There is no automatic resend, RX window or gateway delivery claim.

## Errata checklist (SWRZ020E, ANA-005 task 4.4 slice)

| Advisory | Disposition |
|---|---|
| SPI read synchronization | MARCSTATE and TXBYTES need two matching consecutive reads inside the operation budget; static registers and FIFO/register writes are unaffected. UT-012 alternates values. |
| Extra byte after aborted TX | No manual IDLE abort and no LED-driven abort; packet handling ends TX itself. Faults use SRES plus full reconfiguration, so modulator state is not reused. IT-013-radio-recovery exercises FIFO SPI error, stalled cleanup and uncertain TX. |
| RX FIFO, WOR, RXFIFO_OVERFLOW | Transmit-only sensor; no RX window, RX FIFO read or WOR. Receivers used for SVT are separately affected. |
| PLL lock detector | GDO0 is sync/end-of-packet (0x06); the lock-detect output is not used. |

No STM8L051F3 errata sheet is in the repository, so STM8 SPI behavior was
checked only against RM0031 (OVR cleared by DR then SR; MODF by SR then CR1
write with SSI set). Obtain the device errata before target qualification.

## Remaining acceptance

UT-012 scripts register readback, FIFO/STX ordering, stale/missing GDO, unstable
status, underflow, SPI faults, deadline boundaries, reset and no replay. These
are protocol tests only. IT-013-radio-recovery composes the real sensor and radio
with fakes for recovery while the LED deadline is active; tools/check_sensor_spi.py
inspects the generated SPI adapter. Main/sleep composition (task 4.5), physical
SPI/CSn/ready behavior and SVT radio/receiver/power evidence remain outstanding. Carrier acceptance remains
868.0..869.0 MHz; output power is accepted within +/-0.5 dB of 0 dBm (owner
approval 2026-12-01, R3). The owner also approved this register table; neither
approval is measured RF evidence.