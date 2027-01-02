# STM8L051F3P6 firmware foundation

## Window sensor status

The Release (production) and Debug (validation) images compose the sensor
lifecycle, CC1101 radio and validation diagnostics. Host and build checks pass
(see [current evidence](tests/verification.md)); target qualification is
partial. Release sleeps between events; Debug retains the UART smoke service,
never sleeps and emits one `LOG:TX:<payload>:EVENT=<cause>` line per radio attempt.

| Profile | Flash / static RAM | SHA-256 (prefix) | Hardware status |
|---|---|---|---|
| Release | 7219 B of 8192 / 219 B | `e5f0e4ff22cd` | Not flashed; no hardware result |
| Debug | 8180 B of 8192 / 221 B | `4b571eb0d7ac` | Flashed and read back; SVT-001 PASS on 2026-12-01 |

NOT RUN or BLOCKED for lack of equipment (stimulus/observation hardware, a radio
receiver, and RF, current, voltage and timing instruments): SVT-002..007, task
6.5 measurements, and measured stack high-water (6.6). Stack safety rests on a
static estimate only (184/256 Release, 183/256 Debug bytes). Nothing here
claims regulatory certification, RF accuracy or battery lifetime. Flash
production only with separate authorization.

Release measures battery voltage with the ADC. Debug instead uses a hardware-free
fixed battery source: packet code 12 (3.0 V), independent of supply voltage.
Debug readings cannot validate battery accuracy, ADC timing or production loading.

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
| `src/platform/debug/` | Hardware-free fixed battery source for Debug only |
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
| `build/firmware/`, `build/firmware-debug/`, `build/host/`, `build/evidence/` | Ignored generated output |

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
cmake --preset firmware-debug
cmake --build --preset firmware-debug
cmake --preset host
cmake --build --preset host
ctest --test-dir build/host -L unit --output-on-failure --no-tests=error
ctest --test-dir build/host -L integration --output-on-failure --no-tests=error
```

Default Release output is `build/firmware/firmware.ihx`; Debug output is
`build/firmware-debug/firmware.ihx`. Each has a map and firmware-profile.json.
Both profiles share compiler/linker flags; only Debug links UART dependencies.
Do not reuse one compiler's cache for the other. API preconditions: C state
pointers are non-null and initialized before advance/reset; invalid zero-bound
initialization preserves existing state. The counter output remains a volatile
RAM byte in the retained validation demonstration. Debug initializes internal
HSI at nominal 16 MHz and USART1
at 115200 8-N-1: PC5 TX, PC6 RX, no flow control. It accepts `RUN:SVT-001\n`
(also CRLF), checks counter initialization/advance/saturation/reset, and replies
`TEST:SVT-001:PASS\n` or `TEST:SVT-001:FAIL:counter\n`. Invalid commands are
discarded through newline. After successful initialization, it sends
`LOG:START\n` once without waiting for a command; no startup PASS is emitted.
Polling, no interrupts.

## Explicit target operations

Flashing through tools/flash.sh and ST-Link V2 requires separate authorization
and a completed, identified image. The default Release output is no longer
UART-enabled. Release has not been qualified on hardware. Read
`tests/validation/README.md` for image identity,
wiring, device access and validation prerequisites. No test task depends on Flash.

VS Code provides Configure (CMake), Build and Flash for the Release (production)
image; Configure Validation (CMake), Build Validation and Flash Validation for
the Debug image; and Configure Host, Build Host, Unit Tests, Integration Tests and
Target Validation. Flash tasks only flash their own profile's image on explicit
run, and no other task depends on them. Target Validation prompts for the port,
baud and the flashed `firmware.ihx`; the runner reads that image's profile
(firmware-profile.json, cross-checked against the linked UART symbols) and
reports NOT RUN before opening the serial port if the image is Release or its
identity cannot be established. It builds and flashes nothing. `--firmware-id`
still works but must be the SHA-256 of an image in build/firmware or
build/firmware-debug. tools/flash.sh prints the image profile and checksum.
A flash needs a separate explicit authorization per image.

`python3 tools/check_firmware.py build/firmware/firmware.ihx --map build/firmware/firmware.map`
checks Intel HEX checksums, address bounds and SDCC map allocation. Static RAM
must remain below 0x0300, leaving the documented 256-byte stack budget. This
is not a measured runtime stack, power or timing guarantee.

`python3 tools/check_builds.py` explicitly checks both firmware profile orders
with native builds,
fresh independent caches, incremental builds, and a host-only SDCC sentinel.
It needs both compilers but never accesses hardware; it is separate from the
native CTest suite. Logs, images and a structured summary go under a unique
`build/evidence/builds-*` directory. See `tests/verification.md` for executed
checks and outstanding target/fresh-container evidence.

`python3 tools/check_profiles.py` compares actual compile policies, map symbols
and profile metadata. `python3 tools/check_sensor_resources.py` builds an
excluded link-only fixture with required drivers and implemented portable logic.
It includes fixture overhead and omits unfinished features, so it is not a
final-image size or fit guarantee. Neither
tool flashes or executes target code.

## Private peripheral drivers

The firmware builds all22 STM8L051F3P6-applicable ST modules into an SDCC
archive and links referenced members only. STSW-STM8016 V1.6.2 / driver V1.6.1
remains private under its bundled license; preserve notices and review permissions
before sharing. See [vendor provenance](third_party/stm8l/README.md) and the
[device inventory](openspec/changes/integrate-stm8l-peripheral-drivers/device-inventory.md).

For ADC, CLK, EXTI, GPIO, ITC, SPI, SYSCFG, TIM4 and USART, the build uses
[tools/archive_stm8.py](tools/archive_stm8.py) to assemble individual functions
from SDCC-generated assembly into separate archive members. Only referenced
functions and their dependencies are linked. Shared constants are separate
members. Vendor sources and compiler flags are unchanged; both profiles use
the same archive policy. Other modules, including RAM-resident Flash routines,
retain their original object boundaries. Unsupported assembly layouts fail the
build rather than silently dropping code. All 399 applicable APIs remain
available and are checked by IT-011, which also runs the selective-link tests.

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