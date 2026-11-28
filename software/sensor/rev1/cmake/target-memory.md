# STM8L051F3P6 memory configuration

Source: `datasheets/stm8l051f3.pdf`, ST DS9178 Rev 4 (September 2018),
Figure 4 on page 26 and Table 8 on page 38. Verified from the supplied local
PDF on 2026-11-23. RM0031 is also supplied under `datasheets/`.

| Region | Inclusive addresses | Capacity/use |
|---|---|---|
| Flash | 0x8000-0x9FFF | 8192 bytes, including reset/vector region |
| RAM | 0x0000-0x03FF | 1024 bytes including stack |
| C static data | 0x0001-0x02FF | At most 767 bytes; address zero excluded |
| Stack budget | 0x0300-0x03FF | 256 bytes reserved by project policy |
| EEPROM | 0x1000-0x10FF | Not used |

SPH/SPL reset to 0x03/0xFF. Explicit `--stack-loc 0x03ff` preserves that
device-specific value. Select `-mstm8 --model-medium --std-c99`,
`--code-loc 0x8000 --code-size 0x2000 --data-loc 0x0001` and
`--iram-size 0x0400 -Wl-bSSEG=0x0300`. The SSEG binding places SDCC's
synthetic stack marker within the reserved RAM range. The 256-byte stack budget is a project limit, not a
claim of measured stack usage. Inspect the map for static data below 0x0300;
inspect generated startup for stack initialization. Code and data region checks
must use actual segment addresses, not HEX file length. SDCC options alone do
not establish stack safety.

Tool evidence: `sdcc --version` reports 4.2.0 #13081; `sdcc -mstm8 --help`
lists these memory-location/size options. CMake 3.28.3 includes
`Platform/Generic-SDCC-C.cmake`, which emits `.rel`, `.ihx` and uses sdar.
Host compiler: GCC 13.3.0. Firmware must exclude Unity, Python and test fakes.

Initial build on 2026-11-23 succeeded with SDCC 4.2.0: 132 Flash bytes,
3 static RAM bytes at 0x0001-0x0003, SSEG marker at 0x0300. Generated startup
loads SP=0x03FF. Shared application sources use a CMake object library because
the initial static archive failed to resolve controller symbols with this toolchain.
## UART extension allocation review (ANA-001)

The final map and image checked on 2026-11-23 give:

| Area | Start | Bytes | End (inclusive) |
|---|---|---|---|
| HOME | 0x8000 | 7 | 0x8006 |
| GSINIT | 0x8007 | 30 | 0x8024 |
| GSFINAL | 0x8025 | 3 | 0x8027 |
| CONST | 0x8028 | 58 | 0x8061 |
| CODE | 0x8062 | 574 | 0x829F |
| DATA | 0x0001 | 6 | 0x0006 |
| SSEG marker | 0x0300 | 1 | 0x0300 |

Flash uses 672/8192 bytes; static RAM uses 6 of the 767-byte project allowance.
SSEG is a synthetic marker, not a measured high-water mark or allocation of
the entire stack. Generated `main.c.asm` loads X=0x03FF then SP=X. The linked
modules are counter, controller, validation, validation_service, main, output
and uart; no Unity or host fake. Parser state occupies three static bytes;
command/response strings are in CONST, not RAM.

The deepest source call chain is main -> validation_service_poll ->
validation_feed -> validation_smoke_test -> counter. The separate TX path
calls platform_uart_write -> wait_set. Counter and output are leaf functions;
there is no recursion, dynamic memory or ISR. UART/clock/GPIO initialization
is now present. Compiler frames and return
addresses still consume stack. The reserved 256 bytes are a conservative
project budget, not proof of runtime worst-case safety. Any future interrupt
nesting, library usage or driver work must revisit this analysis.

`python3 tools/check_firmware.py build/firmware/firmware.ihx --map build/firmware/firmware.map`
checks the actual Intel HEX checksums, region bounds and host-library exclusion.
Cross-build logs, independent maps, tool versions and source/image SHA256 values
for the pre-UART baseline are retained under `build/evidence/build-isolation-verified/`.
UART extension verification is recorded separately in `tests/verification.md`
and `build/evidence/uart-build-isolation/summary.json`, including matching image
SHA256 values for the independent and current builds.
Runtime stack depth, hardware timing and power remain unmeasured. This analysis
and successful compilation do not establish target execution or SVT-001.