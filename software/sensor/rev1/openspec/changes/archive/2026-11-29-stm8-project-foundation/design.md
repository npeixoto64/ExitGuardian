# Design: stm8-project-foundation

## Overview
Scope update (2026-11-29): SWR-010 and IT-009 were withdrawn, including the
dependency-pin regression. The implemented build/editor workflow and dependency
setup below are retained design choices, not fresh-environment acceptance gates.

Approved UART extension (2026-11-23): configure nominal 16 MHz HSI, USART1 at
115200 8-N-1 and PC5/PC6 via SYSCFG remapping. A polling interface reports
no-data, byte or receive-error. A bounded portable parser accepts only
RUN:SVT-001 with LF/CRLF and runs a counter initialization, advance, saturation
and reset check before emitting PASS; failure emits FAIL:counter. Malformed
input and receive errors discard through LF. No unsolicited PASS, interrupts,
DMA, heap, automatic flashing or target execution is introduced. This replaces
the original no-UART design statements below.

Use two independent CMake configurations over one source tree: SDCC produces minimal STM8 firmware; GCC produces native Unity executables. CTest selects host suites by label. A separate Python command drives explicitly requested target validation through UART and is never part of default host test execution.

Observed starting point: only `.devcontainer/`, `.vscode/`, and `openspec/` exist. Existing tasks expect a missing toolchain and flash helper. The installed container tools support this approach. Unity and Python serial dependencies are proposed additions, not existing installations.

Proposed layout (generated paths are ignored by Git):

```text
/
+-- CMakeLists.txt
+-- CMakePresets.json
+-- README.md
+-- .gitignore
+-- cmake/
|   +-- toolchain-stm8-sdcc.cmake
+-- include/
|   +-- app/                    Portable public headers
|   +-- platform/               Narrow hardware-facing interfaces
+-- src/
|   +-- app/                    Portable counter and controller example
|   +-- platform/stm8/          Target adapter and future device code
|   +-- main.c                 Minimal target composition/entry point
+-- tests/
|   +-- CMakeLists.txt
|   +-- README.md              Suite ownership and execution
|   +-- traceability.md        SWR -> module -> test mapping
|   +-- unit/                  Unity C tests; Python runner unit tests
|   +-- integration/           Host C/Python cross-module tests
|   +-- support/               Fakes, fixtures, controlled failure fixture
|   +-- validation/
|       +-- README.md          Equipment, firmware contract, procedure
|       +-- runner.py          Explicit target validation CLI
|       +-- protocol.py        Pure response parsing
|       +-- cases.json         IDs and SWR mapping; no board secrets
|       +-- requirements.txt   Pinned host serial dependency
+-- third_party/
|   +-- unity/                 Vendored pinned upstream release
+-- tools/
|   +-- flash.sh               Explicit stm8flash wrapper
+-- build/
|   +-- firmware/              SDCC cache, firmware.ihx, map files
|   +-- host/                  GCC cache, test executables
|   +-- evidence/              Run-specific logs and summaries
+-- .venv/                     Optional host Python environment
+-- openspec/                  Existing specifications and changes
```

Do not create empty placeholders for speculative peripherals. Each introduced directory has working code or useful documentation. Preserve existing OpenSpec and container settings except narrowly required dependency/setup changes during implementation.

## Architecture / module changes
| Module | Responsibility | Change |
|---|---|---|
| Root CMake/presets | Choose firmware or host mode with distinct caches | New; SWR-002, SWR-003 |
| Portable application | Small bounded counter plus controller calling an output interface | New example; SWR-004, SWR-005 |
| Platform interface | Publish a byte-sized example state without leaking device types | New; SWR-001, SWR-003 |
| STM8 adapter/main | Compose counter, polling UART and portable validation service | New; SWR-002, SWR-011 |
| Unit suite | Isolate counter behavior and runner parser/deadline logic | New; SWR-004, SWR-006, SWR-007 |
| Integration suite | Exercise controller/counter/fake and runner/transport/evidence interactions | New; SWR-005 through SWR-009 |
| Validation runner | Explicit UART request, deadline, parsing, transcript and summary | New; SWR-006 through SWR-009 |
| Documentation/editor tasks | Stable entry points and traceability | New/update; SWR-001, SWR-009 |

```text
                         portable application
                          /                 \
                         v                   v
                STM8 platform adapter    host fake adapter
                         |                   |
                         v                   v
                   firmware.ihx       Unity unit/integration

Python runner --> UART transport --> compatible target test firmware
       |
       +--> simulated transport in HOST integration tests only
```

### Build and dependency strategy
- Use root cache option `BUILD_FIRMWARE` selected by presets before defining targets. Presets `firmware` and `host` use `build/firmware` and `build/host` respectively. The host preset selects GCC and never loads the STM8 toolchain; the firmware preset excludes CTest, Unity, Python, and fakes.
- The toolchain selects SDCC's STM8 backend, Generic target system, and cross-compilation checks that do not execute target binaries. Use CMake's SDCC support, adding only linker/options needed for this device. Verify actual installed SDCC output and map formats in IT-001.
- Firmware includes the actual example sources, validation parser/service, `main`, output adapter and UART driver. Use toolchain startup support; no interrupt/vector code or unused peripherals are added.
- Verify flash/RAM regions and stack allowance against STM8L051F3P6 vendor documentation before setting linker limits. Preserve map/linker reports and check region placement, not merely total HEX text size.
- Vendor only Unity's required upstream sources with its license and exact version/provenance; do not fetch during configure. Select a released compatible version and record it during implementation. Do not copy test libraries into firmware sources.
- Use Python `unittest` for runner tests, with injectable transport and monotonic clock. Import pyserial only for real serial transport. Pin pyserial in a requirements file installed into `.venv`; do not modify system Python with unrestricted pip. A fresh setup may use the network; subsequent host builds/tests must not.
- Register C and Python host tests with CTest labels `unit` and `integration` and stable test IDs. Use `--no-tests=error`. A deliberately failing fixture is excluded from normal discovery and invoked only by a parent self-check expecting a nonzero result.

Proposed entry points:

```text
cmake --preset firmware
cmake --build --preset firmware
cmake --preset host
cmake --build --preset host
ctest --test-dir build/host -L unit --output-on-failure --no-tests=error
ctest --test-dir build/host -L integration --output-on-failure --no-tests=error
.venv/bin/python tests/validation/runner.py --test-id SVT-001 \
  --port <device> --baud <configured-baud> --timeout 5 \
  --firmware-id <verified-image-id> --output <run-directory>
```

Editor tasks mirror these commands and prompt for target settings rather than supplying guessed board values. Preserve Configure/Build/Flash task labels where practical; update Flash to `build/firmware/firmware.ihx` and provide its missing helper. The helper validates the image and a documented supported MCU selector, propagates stm8flash errors, and runs only on explicit request. No test task depends on Flash. Hardware execution is not required to verify task wiring.

## Interfaces
### Portable C example
A counter uses `uint8_t` state and an explicit upper bound. Initialization rejects a zero upper bound without changing valid state; advancing saturates at the bound without wrapping; resetting returns to zero. A tiny controller calls the counter and publishes state through a plain C platform function. Unit tests isolate the counter; integration tests verify controller sequencing and published values with a link-time fake. The target adapter stores the example output in a volatile byte so the example remains observable without assuming GPIO wiring. This is scaffold demonstration behavior, not a product feature.

Headers under `include/app/` and `include/platform/` contain portable types and declarations only. Compiler attributes, memory-mapped addresses, and interrupt definitions stay under `src/platform/stm8/`. No heap allocation or runtime dependency-injection framework is needed.

### Target validation contract
- The case registry maps `SVT-001` to SWR-006, SWR-009 and SWR-011. The current rebuilt image implements the handler; older pre-UART images do not. Building it alone does not update the board or establish target execution.
- The operator verifies firmware identity and UART settings before invocation. Require explicit port, positive baud, known case ID, firmware ID, and positive finite timeout; no port autodetection or automatic flashing.
- Use 8-N-1 with no flow control unless a later change extends the contract. Clear pre-request buffered input, then send ASCII `RUN:SVT-001\n`. Start the overall deadline before attempting the write; bound writes and reads by remaining time.
- Accept a complete LF-terminated response, tolerating CRLF: `TEST:SVT-001:PASS` or `TEST:SVT-001:FAIL:<nonempty-reason>`. Debug records use `LOG:`. Unknown IDs, malformed records, and partial lines are logged but cannot yield PASS.
- Only one request per process; no automatic retry. Clearing queued bytes prevents replay of already-buffered results, but this simple protocol cannot distinguish a delayed matching response from a previous external invocation. The procedure requires a quiescent/reset target and no other serial reader before starting. Nonce-based correlation is deferred unless concurrency/retries are later required.
- Default deadline: 5 seconds. Bound an in-progress line to 256 bytes; discard oversized lines through their next newline, and check the deadline while discarding. Stream transcripts to disk rather than retaining them in memory. Put a 1 MiB transcript cap on an attempt; reaching it gives FAIL with an explicit reason.
- Exit status: 0 for PASS with complete evidence, 1 for a started FAIL, 2 for NOT RUN before start, and 3 for runner/configuration/evidence errors. All unsuccessful paths include a reason on stderr; create evidence where possible. Missing required hardware settings or an unopenable device uses NOT RUN; syntactically invalid arguments use runner error.
- Structured summary includes case/SWR IDs, mode (real or simulated), outcome, reason, timestamps, elapsed time, command/configuration, tool environment, firmware ID, serial settings, and transcript path. Never label simulated results SVT execution evidence.

## Hardware dependencies
| Peripheral / hardware | Usage | Host-test strategy |
|---|---|---|
| STM8L051F3P6 | Firmware compilation and eventual execution | Compile/link check plus map analysis; no host timing claim |
| ST-Link V2 | Explicit flashing only | Inspect helper/task wiring without opening USB |
| GPIO | PC5 TX push-pull; PC6 RX pull-up input, no RX interrupt | Portable UART fake; register review remains distinct from hardware evidence |
| UART and serial adapter | USART1 remapped to PC5/PC6, nominal 16 MHz HSI, 115200 8-N-1 | C service UART fake and Python byte-stream fake |
| Timer | Host monotonic deadline only | Fake monotonic clock in unit tests |
| Interrupts | None introduced by the example | Keep future declarations target-local |

The container exposes USB, but that does not prove access to a particular host serial node. The target README must describe serial-device mapping/permissions and electrical voltage compatibility. Do not broaden container privileges as part of this change.

## Timing and concurrency
- Timing constraints: O(1) bounded example operations; no MCU timing guarantee. The validation attempt has one overall deadline, not a fresh timeout for each received line.
- Interrupt interactions: none in the minimal example; no register access in shared logic.
- Critical sections: none required for this single-threaded scaffold.
- State transitions: example initialization/advance/saturation/reset; runner preflight -> awaiting response -> PASS/FAIL, or preflight -> NOT RUN. Terminal states close the port and evidence streams.

## Resource impact
- Flash: example C, parser/service, UART/output adapters, startup and necessary SDCC runtime routines. Inspect link map; Unity/host dependencies must be absent.
- RAM: fixed example state and stack; no dynamic allocation. Compare static allocations and a documented stack budget with vendor device limits; call out unmeasured runtime stack headroom.
- CPU: no background interrupts added. Minimal firmware loops without claiming energy efficiency.
- Power: unchanged/unspecified for the foundation; neither host tests nor compilation verify power consumption.

## Error handling
Configuration failures and failed assertions propagate nonzero status. Native selection must not silently run zero tests. In validation, an unavailable device before start is NOT RUN, while write/read failure or timeout after start is FAIL. Evidence write failure is a runner error, never PASS. Host tests use disposable output directories and do not touch physical serial/USB devices.

## Testability
Compile the same portable source files into the firmware and host binaries, not test-only copies. Link fakes at the platform boundary. Python parser tests use bytes directly; runner integration tests combine the real parsing/state/reporting path with a fake transport. Include a short real-clock deadline test in addition to deterministic fake-clock cases. Keep hardware SVT manual/opt-in and report it separately.

Preserve test-to-requirement mappings in `tests/traceability.md`, with module ownership and result-log conventions. Unit/integration CTest output and Python evidence belong under ignored run-specific output directories. Human review records INS/ANA results explicitly; no generated success claims.

## Alternatives considered
- A single CMake cache for GCC and SDCC: rejected because compiler selection is configuration-wide and target outputs cannot run natively.
- Python-only tests of rewritten application logic: rejected because they would not exercise the C firmware source.
- Emulator/on-target unit tests as the default: deferred; this foundation requires fast x64 tests without equipment.
- Empty folders only: rejected because they do not prove build/test integration.
- Full peripheral library/interrupt-driven UART: deferred. The approved extension supplies only the confirmed HSI/PC5/PC6 polling UART and smoke handler.
- Automatic dependency downloads on every configure: rejected in favor of explicit setup and pinned inputs.