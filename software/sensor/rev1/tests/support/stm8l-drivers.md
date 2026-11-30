# Target-only STM8L driver checks

These fixtures are compile/link evidence for IT-011, not executable hardware
tests. Never flash their images. They are not registered with native CTest.

```sh
cmake --preset firmware
cmake --build --preset firmware --target firmware stm8l_archive_probe
cmake --build --preset firmware --target check_stm8l_drivers
```

The archive probe references USART_Init, proving selective USART-to-CLK archive
resolution. `check_stm8l_drivers` uses the actual SDCC compile command from the
target compilation database. It checks provenance, exact module/archive lists,
preprocessed public declarations against compiled object definitions, and one
bounded link fixture per module under the production memory limits. The two
hardware-inapplicable functions documented in device-inventory.md are excluded
from required API coverage; no applicable function is omitted.

The compiler fixture checks standard/vendor header ordering, pointer/integer
widths, naked CC-register return, interrupt and trap vector/return instructions,
and CPU intrinsics. The negative fixture removes the ADC member from a private
copy of the archive and requires unresolved ADC_Init to produce link failure.
No production archive is modified by this test.

The approved I2C divider correction also has 21 SDCC constant-packing vectors
using the actual production expression, covering the 8-bit boundary, divisor
800 (16 MHz / 10 kHz standard mode), the 12-bit maximum, and mode-bit preservation.
A disposable copy of the original premature cast must produce mismatches. This
is a generated-code regression, not physical I2C execution or a new baud policy.

Each run creates a unique `build/evidence/it-011-<UTC>-<id>/` directory containing
summary.json, exact command/exit records, logs, generated fixture sources,
images/maps/assembly and source/archive/object hashes. Failure retains its logs
and a FAIL summary. Ordinary firmware builds compile the complete archive but
do not run these checks or select all archive members into the production image.

IT-011 is not IT-012: normal linking of Flash functions does not prove RAM
placement, safe Flash-unavailable call paths, or physical Flash operation.
Run `cmake --build --preset firmware --target check_stm8l_ram` for IT-012.
It links every RAM API with RAM-only callers, verifies the packed Flash load
image, exact bounded copy, lower-RAM buffer and stack reservation, then rejects
real linked Flash-dependency and stack-overlap negatives. Evidence goes to a
unique `build/evidence/it-012-<UTC>-<id>/` directory. No image is executed.

The instruction fingerprints in stm8l-ram-review.json pin the reviewed SDCC
4.2.0 output, including absolute accesses, indirect returns and recovery paths.
Changes require a new ANA-002 review, not automatic fingerprint acceptance.
The analysis and caller preconditions are in the change's ram-execution.md.
Likewise these images do not validate UART wiring or the migrated application.