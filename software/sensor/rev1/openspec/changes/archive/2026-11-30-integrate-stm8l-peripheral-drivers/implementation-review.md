# Implementation review

## 2026-11-30: Task 1.1 prerequisite review

Scope: INS-003 planning/coverage review for SWR-001, SWR-002, SWR-003,
SWR-009, SWR-011 and SWR-012 through SWR-017. Reviewed proposal.md,
specs/stm8l-peripheral-drivers/spec.md, design.md,
diagrams/driver-integration.puml, test-plan.md, tasks.md and the retained
../../specs/project-foundation/spec.md. Environment: Linux development
container, workspace /workspace; no Git metadata is present.

| Contract | Review result |
|---|---|
| SWR-001 / SWR-012 | Vendor ownership and reproducible patches are distinct from platform policy; full license review gates integration (INS-005). |
| SWR-002 / SWR-013 | All applicable modules must compile, with explicit inventory and per-module link coverage; production selects archive members (INS-006, IT-011, IT-001, ANA-001). |
| SWR-003 | Diagram and design keep ST headers, SDCC and target fixtures outside native builds; UT-005 shares only the pure production helper (IT-002). |
| SWR-009 | Test plan maps each new requirement to inspection, analysis or execution evidence; historical results cannot validate this change (INS-003). |
| SWR-011 / SWR-014 | Public UART interface and smoke protocol remain unchanged; vendor-backed physical operation requires a new authorized SVT-001 (INS-007, IT-010). |
| SWR-015 | Agreed divisor is 139, BRR2=0x0B before BRR1=0x08; quotient/remainder rounding avoids addition overflow and rounds ties upward (UT-005, ANA-003). |
| SWR-016 | Retains HSI/LSE checks and trim, 65535-read bounds, single SR-before-DR sampling, receive error handling, and TC for empty strings (INS-007, ANA-003, UT-004, IT-010). |
| SWR-017 | Complete RAM execution paths, copying, dependencies and interrupt/return preconditions must fit below 0x0300 (IT-012, ANA-002). |

The nominal baud is 16000000 / 139 = approximately 115107.91, or -0.07994%
divider error; oscillator tolerance is separate. Static compile/link and RAM
analysis do not establish physical peripheral operation. SVT-001 only validates
the migrated UART smoke path, not all peripherals or Flash-write operations.
Runtime stack high-water remains unmeasured. SWR-010 and IT-009 remain retired.

Result: prerequisite review complete; no planning coverage gap found. This is
not final INS-003 PASS or implementation acceptance. All implementation and
execution cases in test-plan.md remain NOT RUN. License, inventory, compiler,
RAM feasibility, memory-fit and separate hardware authorization gates remain.

Validation: `openspec validate integrate-stm8l-peripheral-drivers --strict`
passed. Refreshed apply instructions confirmed task 1.1 done, 1/29 complete.

## 2026-11-30: Task 1.2 license gate (BLOCKED)

Read all three pages of the bundled MCD-ST Liberty SW License Agreement V2,
dated November 16, 2011. This is an engineering prerequisite review, not legal
advice or an assertion that the owner has accepted the agreement.

### Source identity and procedure

- Archive: `vendor-downloads/stsw-stm8016.zip`.
- Archive SHA256:
	`4a4fa80af59421449674266bd48f1f7638bad2cb3cb44a66e8b4eddc3d29ddf3`.
- Archive root: `STM8L15x-16x-05x-AL31-L_StdPeriph_Lib/`.
- Root `Release_Notes.html`: package V1.6.2, September 30, 2014.
- `Libraries/STM8L15x_StdPeriph_Driver/Release_Notes.html`: driver V1.6.1,
	September 30, 2014; confirmed by `src/stm8l15x_usart.c` metadata.
- License member: archive root plus
	`MCD-ST Liberty SW License Agreement V2.pdf`.
- License PDF SHA256:
	`73b53ca48aca9e6a64bfc0369b99cb403a402164aaa91937772f9ad43f2a4291`.
- Ran `sha256sum vendor-downloads/stsw-stm8016.zip`; read members with
	Python `zipfile.ZipFile.read`, and hashed the PDF with `hashlib.sha256`.
	Read the PDF from `io.BytesIO` using `pypdf.PdfReader`; extracted and reviewed
	each of its three pages using `page.extract_text()`. Parsed release HTML with
	`html.parser.HTMLParser`.
- Reader installation: `pip3 install --target "$TMPDIR/stm8-license-reader" pypdf`
	installed pypdf 7.2.0. No project dependency was added. Extraction stayed in
	memory; no vendor source was imported or executed.

### Applicable conditions

| License location | Condition relevant to integration |
|---|---|
| Page 1, opening terms | Use implies acceptance; the owner must agree before use. |
| Page 1, Definitions / License (i)-(iv) | The limited, revocable, non-transferable and non-sublicensable grant permits copies and derivatives for the stated Product purposes. Software and derivatives must execute solely on ST-manufactured microcontrollers. Product distribution is expressly addressed, not an unrestricted source-publication grant. |
| Page 1, Ownership and Copyright | ST/licensors retain title. Copyright notices must not be removed; unauthorized copying must be prevented. Retain the agreement and existing notices in any permitted integration. |
| Pages 1-2, Restrictions | Commercial distribution of the software itself is restricted unless expressly allowed. Source relating to or based on the software must not be made available or sublicensed except as permitted by the License section. Non-ST processor use/adaptation requires a separate ST license. Source protection and cooperation in investigating unauthorized distribution are required. |
| Pages 2-3, No Warranty / Limitation of Liabilities | Software is supplied as-is; suitability and local derivatives are the user's responsibility. No support or continued production commitment is made; liability exclusions and the stated USD 100 aggregate cap apply subject to law. |
| Page 3, Termination | Uncured material breach can terminate the agreement; return/destruction obligations and the stated exception for prior ST-device Products apply. |
| Page 3, remaining provisions | Swiss law/Geneva jurisdiction, severability, non-waiver, assignment requiring prior written consent, and no agency/partnership provisions also apply. |

### Unresolved permissions and required decision

1. The intended audience and distribution of this workspace are not specified.
	 The plan checks adapted sources and patches into `third_party/stm8l/`.
	 Confirm whether this is restricted internal development for the ST Product
	 or whether source is to be shared/published, and establish permission for
	 any intended source redistribution. Do not assume an open-source grant.
2. UT-005 runs a new private production helper on x64. The design calls for
	 hardware-independent project code, but any vendor-derived content in that
	 helper raises the non-ST execution restriction. Confirm an independently
	 authored, non-vendor-derived helper boundary and its licensing treatment,
	 or obtain permission covering the intended host use. Do not silently remove
	 UT-005 or substitute a second calculation for the production helper.
3. The owner must confirm acceptance of applicable terms and resolve any
	 interpretation/permission questions with ST or qualified counsel as needed.

Result: INS-005 BLOCKED at the license prerequisite. Task 1.2 remains unchecked
because required permissions are unresolved, despite completion of the document
reading and identity checks. Final reproduction/notice inspection is NOT RUN.
Task 1.3 and subsequent integration tasks have not started. No firmware build,
host regression, hardware access or physical validation occurred in this session.

### Owner decision: gate resolved, 2026-11-30

After reviewing the restrictions above, the owner authorized modification and
confirmed that the adapted sources remain private. Proceed only within this
private STM8 Product development scope, retaining the license and notices.
This decision does not authorize public source distribution or use of ST code
on non-ST processors. Reopen the review before changing that scope.

The shared baud helper will be independently authored from the mathematical
contract in the design, without copying or adapting vendor implementation code.
Only that project-owned arithmetic helper executes on x64; ST driver code and
device headers remain target-only. Production USART must call the same helper
tested by UT-005, as already required by the design.

Task 1.2 is complete: license read, conditions and identities recorded, and
the private-use decision resolves the prerequisite block. INS-005 as a whole
is still NOT RUN pending final import/notices and patch-reproduction checks.
The earlier BLOCKED entry is retained as historical evidence, not current status.

## 2026-11-30: Task 2.1 baseline import

Executed `python3 tools/stm8l_vendor.py import` then
`python3 tools/stm8l_vendor.py verify`: both exited zero. Imported 22 applicable
source modules and all 29 vendor headers, plus the exact license and two release
documents (54 original identities). All 51 source/header files reproduce from
the recorded baseline. No adaptations yet: ordered patch series is empty.
Original CRLF and normalized LF hashes are both recorded in
third_party/stm8l/manifest.json; normalization is explicit, not an unrecorded
compiler patch. The license and release documents remain byte-identical.

Final INS-005 and INS-006 remain NOT RUN pending adapted-source reproduction and
build/function completeness checks. No target or host build has run yet.

## 2026-11-30: Task 2.2 initial compiler adaptation

SDCC 4.2.0 #13081, `-mstm8 --model-medium --std-c99 --opt-code-size`,
`-DSTM8L05X_LD_VL`, include paths `third_party/stm8l/inc` and
`src/platform/stm8`: compiled stm8l15x_itc.c and linked
tests/support/stm8l_compiler.c with that object, both with and without
`-DSTANDARD_HEADERS_FIRST`. All three commands exited zero. Temporary outputs
were `$TMPDIR/stm8l-itc.*`, `stm8l-compiler.*` and
`stm8l-compiler-standard-first.*`; durable fixture checks follow in IT-011.

Generated assembly: ITC_GetCPUCC is naked `push cc; pop a; ret`, so it samples
CC before any generated flag-changing prologue, balances its one-byte push/pop
and returns in A. The generated caller stores A. IRQ25 and trap vector entries
target their respective handlers; each handler ends in `iret`. The intrinsic
fixture contains `sim`, `rim`, `nop`, `trap`, `wfi`, `wfe`, and `halt` as expected.
Compile-time checks confirm 2-byte pointers and 4-byte uint32_t. Both header
orders use standard fixed-width and boolean types without conflicts. Large-model
preprocessing emits the intended unsupported-model error; its actual macro is
`__SDCC_MODEL_LARGE`.

The medium-model memory qualifiers use the compiler's default 16-bit unified
addressing; EEPROM writes still require the Flash driver/unlock preconditions.
No far-addressing support is claimed. `RAM_EXECUTION` explicitly errors until
the separately tracked RAM implementation exists. No RAM support is inferred
from normal Flash compilation. Assertions are explicitly disabled in the
target-owned configuration; no production application header changed.

`python3 tools/stm8l_vendor.py record --patch-name 0001-sdcc-compiler.patch`
and `python3 tools/stm8l_vendor.py verify` exited zero: 54 baseline identities,
one patch, 51 reproduced source/header files. Full IT-011 and ANA-002 remain
pending the complete module and RAM checks; nothing was executed on hardware.

## 2026-11-30: Task 2.3 archive integration

`cmake --preset firmware` and `cmake --build --preset firmware --target firmware
stm8l_archive_probe` now pass. Initial attempts exposed two case-sensitive TIM
header include mismatches, corrected in 0002-case-sensitive-includes.patch, and
an unresolved USART_Init caused by CMake's cached host `ar -rc` archive rule.
Explicit firmware `sdar -rcs` resolves the symbol and its transitive CLK
dependency; direct linking of all peripheral objects was not used.

The probe map selects stm8l15x_usart.c.rel, stm8l15x_clk.c.rel and SDCC's
_divulong.rel only. The unchanged production firmware selects no vendor member.
All 22 applicable modules appear in firmware compile_commands.json.
`cmake --preset host` and `cmake --build --preset host` pass; JSON inspection
confirms no ST include/device definition in native commands or in the portable
target application object-library commands. Full sentinel IT-002 remains pending.

`python3 tools/stm8l_vendor.py verify` passes with two ordered patches and all
54 baseline identities / 51 source-header files. SDCC warns that USART_IT is
unused in USART_ClearITPendingBit: the vendor supports only clearing TC there,
and the parameter is used only by the disabled assertion. No stub was added.
Resource and complete-symbol evidence follow in later checks. Firmware was not
flashed and the probe was not executed on a device.

## 2026-11-30: Task 2.4 checker implementation

`cmake --preset firmware` followed by
`cmake --build --preset firmware --target check_stm8l_drivers` exited zero.
Evidence: build/evidence/it-011-20261130T111445Z-4a39803c/summary.json and
commands.json. All 22 per-module link fixtures and 399 applicable public
definitions passed, both header orders and CPU entry checks passed, and the
disposable missing-ADC-definition link failed as expected. No images executed.
Exact commands and scope are documented in tests/support/stm8l-drivers.md.
The final clean execution for task 2.5 follows the remaining RI device fix.

## 2026-11-30: Task 2.5 verification and scope pause

The RI reset correction is recorded in 0003-low-density-ri-reset.patch.
Compiled SYSCFG_RIDeInit no longer writes 0x5431/0x5432 and still resets
supported switch registers. Its public signature and availability are retained.

Executed `cmake --build --preset firmware --clean-first --target firmware
stm8l_archive_probe` with pipeline failure propagation and retained output in
build/evidence/stm8l-clean-20261130T1116.log: exit zero, all 22 driver modules
compiled, production and transitive archive probe linked. Then executed
`cmake --build --preset firmware --target check_stm8l_drivers`: exit zero.
Evidence: build/evidence/it-011-20261130T111603Z-78da1208/ contains summary.json,
commands.json, archive membership/hash, per-module declaration/definition
coverage and object hashes, all fixture images/maps and driver assembly.
IT-011 PASS for this intermediate source identity: 22 modules, 399 required
public definitions, both header orders, CPU entry checks, and expected negative
missing-definition rejection. This is not final migrated-image acceptance.

### Upstream I2C divider defect: decision required

The clean build emitted SDCC warning 116 at
third_party/stm8l/src/stm8l15x_i2c.c:274. I2C_Init narrows `result` to uint8_t
before shifting right by eight to form CCRH. Consequently CCRH's divider bits
are always zero. The generated i2c-driver.asm retained in the IT-011 evidence
shows that the write contains only tmpccrh, not the high bits of result.

Concrete arithmetic check, executed on the host without vendor code or MMIO:
at 16000000 Hz input and 10000 Hz requested standard-mode output, the required
divisor is 800 (0x0320). Expected CCRH divider bits are 3; actual bits are 0,
so the encoded divisor is 32 and nominal SCL is 250000 Hz. The requested rate
passes the vendor IS_I2C_OUTPUT_CLOCK_FREQ domain. This defect exists in the
original imported source, not in our compiler patch. It also exists independently
of SDCC integer promotion because the high bits were already discarded.

The inspected RTC time/alarm optimizer warnings concern assertion-only branches
whose bodies become empty under the explicit non-asserting configuration. The
USART unused-parameter warning is explained above. Neither was silently suppressed.

Task 2.5 remains unchecked, and the remaining ANA-002 review is BLOCKED pending
a scope decision. The approved plan specifically identifies compiler adaptation,
device applicability, RAM support and a USART baud correction; correcting this
additional I2C behavior needs an explicit decision rather than an unrecorded
peripheral change. Recommended next step: approve a separate I2C divisor-width
patch and focused regression/generated-code check, then rerun IT-011 and resume
the RAM gate. No I2C fix has been applied and no API has been excluded to hide
the defect. Tasks 3.1 onward have not started; UART is not migrated.

### Approved I2C correction and compiler gate completion

On 2026-11-30 the owner approved the separate I2C correction and focused
regression. Patch 0004-i2c-divider-width.patch shifts the 32-bit divisor before
narrowing its masked high bits. Public signatures and other I2C behavior are
unchanged. No additional valid-rate or rounding policy is introduced.

The production I2C source compiles without warning 116. Its SDCC assembly now
loads the divisor high byte, masks with 0x0f, combines mode bits, and writes
CCRH. The adjacent CCRL write is unchanged. tools/check_stm8l_i2c.py extracts
the actual production packing expression and compiles 21 target-only vectors:
divisors 4, 80, 255, 256, 257, 800, 4095 with mode bits 0, 0x80 and 0xc0.
Each emitted constant register value matches the independently computed expected
high byte. Reintroducing the original premature cast in a disposable fixture is
detected. The negative fixture's warning 116 is expected, not a production warning.
No vendor code was executed on x64, and no physical I2C test is claimed.

`cmake --build --preset firmware --target firmware stm8l_archive_probe
check_stm8l_drivers` exited zero. Evidence:
build/evidence/it-011-20261130T112829Z-5e7d7a70/summary.json and commands.json
retain 22 module links, 399 public definitions, compiler/version and object/archive
identities, CPU/header checks, missing-definition negative result and all I2C
vectors. Four vendor patches reproduce successfully. Task 2.5 is complete;
ANA-002 compiler portion passes, while its RAM execution portion remains NOT RUN.
The earlier I2C scope block is resolved, not waived. UART migration is still pending.

## 2026-11-30: final software gates, hardware pause

Tasks3.1-5.6 are complete. RAM implementation/review is in ram-execution.md;
UART source/generated-code review is in uart-review.md; the private arithmetic
contract and focused UT-005 evidence are in src/platform/stm8/baud.md.

INS-005 final reproduction: `python3 tools/stm8l_vendor.py verify` exits zero,
54 original identities, six ordered patches, 52 adapted C/header files. License
and release metadata remain byte-identical to the recorded archive. Patches:
0001 SDCC compiler/ITC, 0002 case-sensitive includes, 0003 low-density RI reset,
0004 owner-approved I2C high-divider correction, 0005 separate SDCC RAM object,
0006 nearest USART divisor/helper call and ordered BRR writes. Patch0005 also
records replacement of legacy non-UTF8 documentation bullets during text editing;
no executable behavior or license clause is represented by those glyphs.
The patch recorder now handles missing final newlines; byte-safe regeneration
repaired the failed intermediate patch. Prior failure evidence is retained.
Project arithmetic/copy code, fixtures and tools are outside the vendor patch
set and have source identities in the respective verification summaries.

INS-006 final inventory matches device-inventory.md: all22 applicable modules
compile, with the Flash module split into ordinary and RAM objects, and all399
required public definitions link in bounded fixtures. Two hardware-inapplicable
functions remain excluded from required coverage; six absent peripheral modules
are not built. No compiler-difficult applicable API was stubbed or excluded.
The private ST ownership boundary, selected STM8 device and original archive
hash remain unchanged. Native arithmetic is independently authored and uses
no ST headers. Final IT-011 also verifies archive membership, header orders,
CPU entries, missing-definition rejection and21 I2C vectors.

Latest retained results:
- IT-011: build/evidence/it-011-20261130T114643Z-4ab9ff4f/summary.json, PASS.
- IT-012/ANA-002: build/evidence/it-012-20261130T114643Z-1b53be8f/summary.json,
	PASS including both linked negative fixtures and reviewed instruction hashes.
- INS-007/ANA-003: build/evidence/ana-003-20261130T114644Z-c241b8d7/summary.json,
	PASS, source effects detailed in uart-review.md.
- Clean target log: build/evidence/stm8l-final-clean-20261130.log, exit zero.
- Native: build/evidence/unit-20261130.log (5/5), integration-20261130.log (7/7),
	uart-boundaries-20261130.log (2/2), ut-005-20261130.log (1/1), all PASS.
- IT-001/IT-002: build/evidence/builds-1124fd40-9ee1-4715-976f-82a1e2db3b0c/
	summary.json, PASS, zero sentinel invocations and no native target dependencies.
	Initial isolation attempt builds-86f07667-796a-41c4-91b2-c3908b5ba261 failed
	because the fresh host cache did not export compile_commands; explicit export
	fixed the checker prerequisite. The source whitelist allows only the private
	hardware-free baud helper from the STM8 source directory.
- ANA-001: cmake/target-memory.md, 3419 Flash bytes, 6 static RAM bytes, no
	production RAM-code/load allocation, startup SP0x03ff; high-water unmeasured.

Final production image SHA256:
adc8b017f286357acba5af766d873984c89d41233d16fa71e7317b07de0400b1.
No hardware access, serial operation or flashing has occurred in this change.
SVT-001 is NOT RUN for this image. Tasks6.1-6.3 require separate owner
authorization and confirmed safe target/adapter voltage, wiring, exclusive
serial device, reset/quiescence and matching image identity. Do not use a
historical UART PASS to close this gate, and never program the link-only fixtures.
Tasks7.1-7.3 final documentation/traceability/completion review remain pending.

Editor-only residual: C/C++ configurationProvider reports intrinsics.h missing
because it does not select the SDCC branch. No workspace c_cpp_properties.json
or settings.json exists to adjust. Actual SDCC compilation and all target
checks pass; no production macro was changed to mask the editor diagnostic.

## 2026-11-30: authorized hardware gate closed

The owner subsequently authorized hardware operations and confirmed3.3 V supply
and UART logic,PC5/PC6 wiring,common GND,SWIM and closed monitors. Hardware
preflight,failed sandbox USB-open log and successful outside-sandbox flash log
are retained under build/evidence/svt-001-20261130-migrated-a7e4132c-*.
The programmer wrote3419 bytes at0x8000;the unchanged image SHA256 above matches
the real runner firmware ID. Owner confirmed reset before the one-shot request.

SVT-001 PASS: build/evidence/svt-001-20261130-migrated-a7e4132c/summary.json
and uart.jsonl,real mode,exit0,0.022647320000032778 seconds,115200 8-N-1,
no flow control,/dev/ttyUSB0. Transcript joins to TEST:SVT-001:PASS\n after
one RUN:SVT-001\n. This supersedes the earlier hardware pause,not historical
failures. No RAM fixture was flashed or physical Flash API tested. Final
ownership/design notes and tests/traceability.md/tests/verification.md now
include all software and physical evidence with the unmeasured limits retained.

Final INS-003 additionally detected missing native logs at the documented paths:
relative CTest --output-log paths had resolved elsewhere. Repeating both complete
native suites and the focused baud/service cases with absolute evidence paths
passed and supplied the cited logs. Structured checks cover all16 active
requirement rows,the final target/isolation summaries,and the real transcript,
deadline,flash log and current image hash. Strict OpenSpec validation passes.
No mandatory license,inventory,RAM-fit or real-UART gate remains open. Runtime
stack high-water and physical Flash API execution remain explicitly unmeasured.