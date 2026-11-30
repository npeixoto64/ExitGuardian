# Private baud calculation

stm8l_baud.c is independently authored project arithmetic, not adapted ST code.
It includes only its private standard-integer header and is compiled unchanged
by the target archive and native UT-005. No vendor headers or MMIO enter that test.

stm8l_baud_divisor accepts nonzero uint32_t clock and baud values. It rounds
clock/baud to the nearest integer, with exact half ties upward, and returns zero
if inputs are zero or the rounded result lies outside 16..65535. That interval
is the USART's nonzero 12-bit mantissa plus four fraction bits (minimum mantissa
one). This mathematical input domain is wider than the MCU's actual <=16 MHz
clock; valid hardware clock and peripheral settings remain caller obligations.

For quotient q and remainder r, r >= baud-r implements the half comparison
without doubling r or adding half the baud to the clock. The early quotient
limit makes the possible increment safe; the final bounds reject 65535.5 and
values below 15.5. Exact 15.5 rounds to 16. No multiplication or uint64_t is
needed in production. At 16000000/115200 the result is 139, not 138.

USART_Init calls this helper before changing registers. Invalid private-helper
inputs return without modifying USART registers; the public void signature is
unchanged. Valid divisors are packed into BRR2 in one write, followed by BRR1.
For 139 these bytes are 0x0b and 0x08. Vendor parameter preconditions still apply.

UT-005 executed on 2026-11-30: `cmake --build --preset host --target
stm8l_baud_tests` and `ctest --test-dir build/host -R '^UT-005$'
--output-on-failure --no-tests=error`, exit zero, one CTest case passed in
0.01 seconds. Log: build/evidence/ut-005-20261130.log. Three Unity tests cover
20 fixed vectors, 65522 divisor positions with three half-boundary neighbors
and one exact integer each, and 20000 deterministic wide-reference comparisons.
The test target compiles src/platform/stm8/stm8l_baud.c directly and links only
Unity. The same source is selected by the SDCC archive's USART member; IT-011
passes at build/evidence/it-011-20261130T114103Z-d4399d71/ after patch 0006.