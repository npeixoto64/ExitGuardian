# Verification evidence

## Real target attempt - 2026-11-23 12:56 UTC

The user explicitly requested compile, flash and serial capture. Firmware
configure/build and image/map checks passed: 672 Flash bytes, six static RAM
bytes, SHA256 f61c7dca4754dea20e0895523360c899fca98e05e078ee6059ff514f1a025005.
`bash tools/flash.sh build/firmware/firmware.ihx` programmed 672 bytes through
ST-Link V2. `stm8flash -c stlinkv2 -p stm8l051f3 -s flash -v build/firmware/firmware.ihx`
verified all 672 image bytes. A subsequent `stm8flash ... -R` reset the board.
Logs: `build/evidence/hardware-20261123/{flash,verify,reset}.log`.

The host kernel exposed the FT232 as ttyUSB0, device 188:0, but its container
node was missing. With authorized unsandboxed access, `/dev/ttyUSB0` was created
as character device 188:0, mode 660. This runtime workaround is not persistent
container configuration. `.venv` was created without ensurepip; system pip's
`--python .venv/bin/python` installed pinned pyserial 3.5 locally.

The real runner opened `/dev/ttyUSB0` at 115200 8-N-1, no flow control, and sent
one `RUN:SVT-001\n`. It received exactly two NUL bytes (`00 00`), then returned
exit 1, FAIL: Timeout awaiting response, elapsed 5.012431 seconds. No matching
response was received and no automatic retry was made. This is now a failed
executed SVT-001 attempt, not NOT RUN or PASS. No firmware source was changed.

Exact command/configuration, timestamps, image identity and raw TX/RX are in
`build/evidence/hardware-20261123/svt-001/summary.json` and `uart.jsonl`.
The capture alone does not distinguish pin/wiring, electrical levels, clock/baud
or peripheral configuration faults. Physical TX/RX crossover, common ground,
safe voltage levels and measured UART timing remain diagnostic prerequisites.
The pre-flash statuses below are historical and superseded by this attempt;
successful target validation remains unresolved.

## Current UART extension - 2026-11-23

The user approved extending the original scope with PC5 TX, PC6 RX, internal
HSI and 115200 baud. The current firmware now supplies SVT-001; all no-UART
statements and 132-byte/3-byte metrics in the historical sections below refer
to the pre-extension image, not the current build.

Implemented: target-only polling USART1 driver; portable constant-memory command
parser and service; real counter smoke check before PASS. Exact request is
`RUN:SVT-001` plus LF or CRLF. Invalid/overlong/error-affected lines cannot
trigger a result and discard through LF. Initialization and TX polling are
finite; failure stops main until reset with no automatic retry. No UART ISR,
DMA, heap, unsolicited PASS or peripheral library was added.

| Check | Command / evidence | Result |
|---|---|---|
| UT-004 | Native build; `ctest --test-dir build/host -R '^UT-004$' -V --no-tests=error --output-log build/host/uart-unit.log` | PASS, three Unity cases |
| IT-010 | `ctest --test-dir build/host -R '^(UT-004|IT-010)$' -V --no-tests=error --output-log build/host/uart-service.log` | PASS, real service/parser/counter with UART fake |
| Host regression | `cmake --preset host`; `cmake --build --preset host`; `ctest --test-dir build/host -V --no-tests=error --output-log build/host/uart-regression.log` | Exit 0; all 12 entries pass, four unit/eight integration |
| IT-001 / ANA-001 | Firmware configure/build; `python3 tools/check_firmware.py build/firmware/firmware.ihx --map build/firmware/firmware.map` | Exit 0; 672 Flash bytes, six static RAM bytes, stack budget preserved |
| IT-002 | `python3 tools/check_builds.py --output build/evidence/uart-build-isolation` | Exit 0; both orders, independent caches, zero SDCC sentinel invocations during host-only work |
| INS-002 / INS-003 | Updated target procedure, registry and traceability; strict OpenSpec validation and ID join | PASS for review; 11 requirements and 20 cases mapped |
| SVT-001 | Not invoked; nothing flashed or reset | NOT RUN |

Build identity: Intel HEX SHA256
`f61c7dca4754dea20e0895523360c899fca98e05e078ee6059ff514f1a025005`.
The current image and independent build-isolation image hashes match. Source
hashes, tool versions, commands/exits and maps are retained under
`build/evidence/uart-build-isolation/`. Tools remain SDCC 4.2.0, GCC 13.3.0,
CMake 3.28.3 and Python 3.12.3 in the existing Linux x64 container.

Register references and initialization review are in `src/platform/stm8/README.md`:
DS9178 Rev 4 and RM0031 Rev 15 verify addresses and remap bits. Generated
assembly writes BRR2 0x0B before BRR1 0x08, enables USART1 clock, and sets
SYSCFG_RMPCR1 bits 5:4 to 10. Divider-only error is -0.07994%; HSI tolerance
and real UART behavior remain unmeasured. `cmake/target-memory.md` records the
updated map and deeper nonrecursive smoke-test call chain. No measured stack,
timing, power or register-side-effect claim follows from compilation.

UT-004 initially failed because its boundary assertion assumed a ten-byte
command; RUN:SVT-001 is eleven bytes. The assertion now derives its bound from
the literal length, and the same check passed. No implementation failure was
hidden by weakening the malformed-input or memory-bound criteria.

Prerequisites: USB discovery detected ST-LINK/V2 (0483:3748) and FT232
(0403:6001); sysfs assigned ttyUSB0, but the last device-node inspection found
no UART node inside this container. User-confirmed pin/clock/baud settings are
recorded; electrical compatibility and flashed image identity are unverified.
An image built here is not evidence that the connected board runs it. No
firmware was flashed or UART opened. The user's terminal context records Unit
Tests exiting 0; full fresh-container/offline/editor acceptance remains open.

Current implementation status: 24/26 tasks complete once extension task 7.3 is
recorded. Tasks 4.4 and 5.4 remain incomplete. SWR-006/SWR-009/SWR-011 still need
real SVT evidence; SWR-010 still needs full fresh-environment evidence. Historical
status and reports below are preserved, not reclassified as current execution.

## 2026-11-23 initial implementation

Environment: Linux development container, SDCC 4.2.0 #13081, GCC 13.3.0,
CMake 3.28.3, Python 3.12.3. No target execution has occurred.

| Check | Command or procedure | Result | Evidence |
|---|---|---|---|
| Initial INS-001 (SWR-001) | Node check of eight ownership READMEs and build/venv/cache ignore patterns | PASS for initial layout only | Each expected file exists with meaningful content; final ownership inspection pending |
| C source compile check (SWR-002/004/005) | `gcc -std=c99 -Wall -Wextra -Werror -pedantic -Iinclude -fsyntax-only src/app/counter.c src/app/controller.c src/platform/stm8/output.c src/main.c` | PASS | Exit 0; no warnings |
| Initial IT-001 (SWR-002) | `cmake --preset firmware --fresh` then `cmake --build --preset firmware` | PASS for configure/link | `build/firmware/firmware.ihx`, `firmware.map`, generated main assembly; 132 Flash bytes, 3 static RAM bytes, SP=0x03FF |
| Initial native build (SWR-003) | `cmake --preset host` then `cmake --build --preset host` | PASS for configure/compile | `build/host/CMakeCache.txt` selects GCC; separate SDCC cache retained; complete IT-002 pending |

Initial firmware linking failed with a static application archive. Replacing
it with shared object-library inputs resolved the symbols. The first map placed
the synthetic SSEG marker after code; binding SSEG to 0x0300 resolved that
placement. Both fixes were followed by successful firmware rebuilds.

## Unit execution

`cmake --preset host && cmake --build --preset host` exited 0. Then
`ctest --test-dir build/host -L unit --repeat until-fail:2 -V --no-tests=error --output-log build/host/unit.log`
exited 0: UT-001, UT-002 and UT-003 each passed twice. The complete assertion
output is retained in `build/host/unit.log`; CMake cache and executables are in
`build/host/`. The same real portable C sources are compiled in strict C99 mode.
UT-001's two Unity assertions produced identical successful output both times.
Python exercised four parser cases and five deterministic deadline cases.

Initial build and host checks do not establish hardware behavior or measured
stack safety. Remaining case outcomes will be recorded separately below.

## Discovery and integration

`cmake --preset host` and
`ctest --test-dir build/host -R '^(IT-003-discovery|IT-004)$' -V --no-tests=error --output-log build/host/discovery.log`
passed (exit 0, two cases). The retained log includes nonempty disjoint suite
selections, real controller/counter/fake assertions, and disposable Unity
fixtures whose unit and integration assertions deliberately failed. Both nested
CTest invocations and the empty-label selection returned 8; the parent asserted
these failures. These expected failures are not default-suite regressions.

`ctest --test-dir build/host -R '^IT-00[5678]$' -V --no-tests=error --output-log build/host/runner.log`
passed (exit 0, four cases). The log retains simulated summaries, TX/RX bytes,
request ordering, and elapsed wall-clock measurements for 0.1-second attempts
(both below 1.1 seconds). PASS/FAIL/NOT RUN metadata, disconnect classification,
stale input, parser composition and evidence-write failures are asserted.
All transport is simulated; this is not SVT-001 evidence.

During development a post-start disconnect incorrectly returned runner error 3;
separating transport operations from evidence I/O corrected it to FAIL 1.
The first noisy wall-clock fixture exceeded the transcript cap before timeout;
its input rate was bounded so it checks the deadline. The independent cap test
still checks bounded output. These failures and their corrections are retained
here rather than represented as initial passes.

## Compiler isolation

`python3 tools/check_builds.py --output build/evidence/build-isolation-verified`
passed, exit 0. `build/evidence/build-isolation-verified/summary.json` retains
commands/exits, tool versions via referenced logs, firmware/source checksums,
compiler cache selections, 132 Flash bytes and 3 static RAM bytes. Separate
firmware/host outputs and maps remain alongside the summary. Both build orders
passed without deleting caches; incremental builds succeeded. A failing SDCC
sentinel in an isolated host PATH had zero invocations during configure/build
and all native tests. Host Ninja rules exclude device composition; the firmware
map excludes Unity and fakes. This closes IT-001 and IT-002, not target SVT.

The initial evidence checker assumed a CMAKE_C_COMPILER cache entry for SDCC;
this toolchain uses STM8_SDCC. The lookup was corrected and all checks rerun in
a new directory. `build/evidence/build-isolation/` preserves that failed attempt.

## Environment and target prerequisites

Read-only inspection found no `docker`, `podman` or `devcontainer` executable,
no `/var/run/docker.sock`, and no `/dev/ttyUSB*` or `/dev/ttyACM*` nodes. No
compatible test image, board wiring/baud, voltage checks or programmer identity
were supplied. The foundation image intentionally has no UART driver.

IT-009 is NOT RUN: fresh container creation is unavailable. Existing-container
CLI builds/tests pass with the terminal sandbox's network restrictions; this is
not proof of fresh dependency setup or fresh-container offline acceptance.
Editor Build and Unit Tests were requested through the task API, but both start
and output lookup returned no terminal. Their editor execution is unverified;
the corresponding CLI commands and task definitions were checked instead.
The Dockerfile's python3-venv addition has not been validated by rebuilding it.

SVT-001 is NOT RUN. Wiring, power, programmer and compatible image identity are
unknown; port access is unavailable in this container. No image was flashed.
The reviewed procedure in `tests/validation/README.md` requires these checks,
explicit flash only when needed, reset/quiescence, exact serial configuration,
and preserved UART evidence. Missing prerequisites are not a target FAIL/PASS.

`python3 tests/validation/runner.py --output build/evidence/target-prerequisites`
returned 2 with NOT RUN, as expected. The retained `summary.json` records
`started: false` and null port/baud/firmware identity; `uart.jsonl` is empty.
This verifies preflight reporting only, not hardware execution despite the
default real-mode setting. No transport is opened when settings are absent.

## Final memory analysis

`cmake --preset firmware && cmake --build --preset firmware` and
`python3 tools/check_firmware.py build/firmware/firmware.ihx --map build/firmware/firmware.map`
exited 0 after final workflow edits. The incremental build reported no work.
ANA-001 passed its static scope: `cmake/target-memory.md` records vendor
regions, each allocated area, generated startup SP, call depth review, host
library exclusion and the unmeasured runtime stack/timing/power limitations.
Actual map/assembly are retained in `build/firmware/`; independent checksummed
build evidence is in `build/evidence/build-isolation-verified/`.

## Final regression

After the production 1 MiB cap assertion was added, host configure/build,
`ctest --test-dir build/host -V --no-tests=error --output-log build/host/regression.log`,
firmware configure/build and the firmware checker all exited 0. All 10 CTest
entries passed (3 unit, 7 integration). Expected nested deliberate failures are
asserted inside IT-003-discovery and do not indicate regression failure. The
retained verbose log contains every case, subprocess exit and measured deadline.
UT-003 now includes six checks, including the actual production transcript cap.
No pre-existing tests were present; this establishes the regression baseline.
IT-009-dependencies verifies pinned inputs only and is not the full IT-009 case.

## Final inspections

GitHub Copilot reviewed the implemented ownership folders, portable includes,
ignore rules, CMake targets/presets, task dependencies, flash helper, dependency
pins, target prerequisites and every requirement/test mapping on 2026-11-23.
INS-001 through INS-004 pass their inspection scope; detailed findings and
all 18 case outcomes are in `tests/traceability.md`. Editor execution and target
execution remain unverified. Editor diagnostics reported no errors in the
queried authored sources/configuration; executable builds/tests are the primary
verification, not the absence of editor diagnostics.

`openspec validate stm8-project-foundation --strict` passed. A Node-based join
of spec requirement headings, test-plan case headings and traceability table
rows confirmed 10/10 requirements and 18/18 cases mapped. Traversal of the
parsed VS Code task dependency graph confirmed no transitive test-to-Flash
dependency. An initial inline Node command hit shell escaping of `!==` before
execution; using an equivalent comparison fixed the invocation, with no source
or acceptance change.

## Acceptance review and remaining work

Reviewed all SWR-001 through SWR-010 acceptance criteria against the implemented
source, tests and evidence. Available host/static checks pass; no acceptance
criteria were removed. The executed failure history above was repaired and
rerun, while the two unavailable execution cases remain explicitly NOT RUN.

- IT-009 needs a newly built container/workspace, dependency setup, network-off
	repetition, and observable non-hardware editor task execution. Existing
	container tooling versions are recorded but the pre-existing Dockerfile's
	upstream branch/latest dependencies are not immutable. No fresh setup claim
	or dependency-reproducibility guarantee is made.
- SVT-001 needs a supplied compatible image, verified board/wiring/power/baud,
	accessible serial device and identified programmer. No UART implementation or
	hardware workaround was added. Obtain these prerequisites before executing
	the documented explicit target procedure.
- Runtime stack high-water usage, timing and power remain unmeasured; the map
	review checks allocation only. Native success does not prove SDCC semantics
	on silicon. The no-nonce UART contract requires reset/quiescence and cannot
	distinguish delayed matching responses from prior external invocations.

OpenSpec implementation status is 21/23 tasks complete, with 4.4 and 5.4 left
unchecked. SWR-006/SWR-009 target coverage and SWR-010 fresh-environment coverage
remain incomplete. Preserve ignored evidence before deleting build outputs.