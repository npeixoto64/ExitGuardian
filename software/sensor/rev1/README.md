# STM8L051F3P6 firmware foundation

Portable C application logic is shared between SDCC firmware and native x64
tests. Hardware-specific implementation is linked only into firmware; host
tests replace its interface with fakes. Target UART validation is a separate,
explicit operation, never part of a host test run.

## Layout

| Location | Ownership |
|---|---|
| `src/app/`, `include/app/` | Portable application implementation and public C APIs |
| `include/platform/` | Portable hardware-facing interfaces |
| `src/platform/stm8/` | STM8 adapters, future register/interrupt code |
| `src/main.c` | Firmware composition and entry point |
| `cmake/` | Cross-compilation configuration and device memory rationale |
| `tests/unit/` | Isolated host C/Python tests |
| `tests/integration/` | Host cross-module tests; no physical hardware |
| `tests/support/` | Shared host fakes and controlled failure fixtures |
| `tests/validation/` | Explicit UART runner, cases and target procedure |
| `third_party/` | Pinned upstream test dependencies |
| `tools/` | Explicit developer operations |
| `datasheets/` | Vendor references supplied for the target |
| `openspec/` | Requirements, design and verification planning |
| `build/firmware/`, `build/host/`, `build/evidence/` | Ignored generated output |

Dependency direction: application -> platform interface; firmware links the
STM8 adapter, host integration links a fake. Public headers never include
device registers or compiler-specific interrupt attributes. Do not copy
application logic into tests. Unity and Python never enter the firmware image.

## Dependency setup

The dev container provides SDCC, GCC, CMake, Ninja and Python. Unity 2.6.1 is
vendored for offline builds. For real UART validation only:

```sh
python3 -m venv .venv
.venv/bin/python -m pip install -r tests/validation/requirements.txt
```

Rebuild the development container after changing its Dockerfile to obtain
`python3-venv`. Host tests use standard-library Python and do not require
pyserial, a virtual environment, or equipment. Setup may download dependencies;
normal configure/build/host tests must not.

## Build and host tests

```sh
cmake --preset firmware
cmake --build --preset firmware
cmake --preset host
cmake --build --preset host
ctest --test-dir build/host -L unit --output-on-failure --no-tests=error
ctest --test-dir build/host -L integration --output-on-failure --no-tests=error
```

Firmware output is `build/firmware/firmware.ihx` with a linker map alongside.
Do not reuse one compiler's cache for the other. API preconditions: C state
pointers are non-null and initialized before advance/reset; invalid zero-bound
initialization preserves existing state. The counter output remains a volatile
RAM byte. Firmware now initializes internal HSI at nominal 16 MHz and USART1
at 115200 8-N-1: PC5 TX, PC6 RX, no flow control. It accepts `RUN:SVT-001\n`
(also CRLF), checks counter initialization/advance/saturation/reset, and replies
`TEST:SVT-001:PASS\n` or `TEST:SVT-001:FAIL:counter\n`. Invalid commands are
discarded through newline. After successful initialization, it sends
`LOG:START\n` once without waiting for a command; no startup PASS is emitted.
Polling, no interrupts.

## Explicit target operations

`bash tools/flash.sh build/firmware/firmware.ihx` programs the UART-enabled image
through ST-Link V2 only when explicitly invoked. Older pre-UART images are not
compatible. Read `tests/validation/README.md` for image identity,
wiring, device access and validation prerequisites. No test task depends on Flash.

VS Code provides Configure (CMake), Build, Flash, Configure Host, Build Host,
Unit Tests, Integration Tests and Target Validation tasks. Target Validation
prompts for verified port, baud and compatible firmware identity, and does not
build or flash anything automatically.

`python3 tools/check_firmware.py build/firmware/firmware.ihx --map build/firmware/firmware.map`
checks Intel HEX checksums, address bounds and SDCC map allocation. Static RAM
must remain below 0x0300, leaving the documented 256-byte stack budget. This
is not a measured runtime stack, power or timing guarantee.

`python3 tools/check_builds.py` explicitly checks both compiler build orders,
fresh independent caches, incremental builds, and a host-only SDCC sentinel.
It needs both compilers but never accesses hardware; it is separate from the
native CTest suite. Logs, images and a structured summary go under a unique
`build/evidence/builds-*` directory. See `tests/verification.md` for executed
checks and outstanding target/fresh-container evidence.

## Private peripheral drivers

The firmware builds all22 STM8L051F3P6-applicable ST modules into an SDCC
archive and links referenced members only. STSW-STM8016 V1.6.2 / driver V1.6.1
remains private under its bundled license; preserve notices and review permissions
before sharing. See [vendor provenance](third_party/stm8l/README.md) and the
[device inventory](openspec/changes/integrate-stm8l-peripheral-drivers/device-inventory.md).

```sh
python3 tools/stm8l_vendor.py verify
cmake --build --preset firmware --target check_stm8l_drivers check_stm8l_ram
python3 tools/check_stm8l_uart.py
```

These checks retain unique evidence directories and never flash their link-only
images. Native UT-005 compiles the same independently authored baud helper used
by USART_Init, without ST headers or MMIO. The UART adapter uses vendor APIs,
divisor139, bounded polls and a single receive-status snapshot.

Optional RAM-dependent Flash consumers require `-DSTM8_FLASH_RAM=ON`, an explicit
platform_flash_ram_init call before use, RAM-safe callers/buffers and interrupts
masked until Flash is accessible again. The post-link packer creates the Flash
load image from code linked at its RAM execution address. The option alone is
not initialization. Read the full [RAM preconditions and analysis](openspec/changes/integrate-stm8l-peripheral-drivers/ram-execution.md)
before using these APIs. Production UART allocates no RAM-code/load image.

The migrated image passed real SVT-001 on2026-11-30. It uses3419 Flash bytes
and6 static RAM bytes; see [verification evidence](tests/verification.md).
This smoke result does not establish physical operation of every peripheral or
RAM Flash routines, measured stack high-water, oscillator tolerance or power.