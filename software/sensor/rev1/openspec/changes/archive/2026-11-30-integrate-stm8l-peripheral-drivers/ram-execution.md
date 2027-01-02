# RAM execution analysis

## Task 3.1: initial feasibility, 2026-11-30

Baseline: four recorded vendor patches; SDCC 4.2.0 #13081, STM8 medium model,
C99, size optimization, STM8L05X_LD_VL. `python3 tools/probe_stm8l_ram.py`
compiled the five production RAM-dependent routines and a RAM power caller,
then linked with `-Wl-bRAMCODE=0x0100`. Exit zero; evidence is
build/evidence/ram-probe-20261130T112947Z-c4341e8b/ (commands, sources, rel,
assembly, image and map). These are link-only artifacts, never flashed.

The actual linker defines `s_RAMCODE=0x0100`, `l_RAMCODE=0x00f4` (244 bytes),
and relocates the power caller to the RAM function addresses. A separate constant
load reservation links at 0x8028 in this probe. This establishes section and
relocation feasibility, not initialization or safe execution of the probe.

| Required entry | Probe address | Dependencies / preconditions |
|---|---|---|
| FLASH_PowerRunModeConfig | 0x0100 | CR1 MMIO and immediate masks; caller and return target must be RAM while EEPM is set. |
| FLASH_GetPowerStatus | 0x0116 | CR1 MMIO only; returns policy bits, not a hardware-ready measurement. |
| FLASH_ProgramBlock | 0x011c | RAM buffer of 64 bytes, bounded valid block number, unlocked region, RAM caller; eight-byte local frame, no external helper. |
| FLASH_EraseBlock | 0x0186 | Four-byte local frame, valid unlocked block, RAM caller; no external helper or constant table. |
| FLASH_WaitForLastOperation | 0x01b5 | IAPSR polling with 65535 timeout; RAM caller must handle completion/error/timeout without fetching unavailable Flash. |

All five routines use immediate constants, stack/RAM data and MMIO. No library
calls, Flash constant loads or jump tables were emitted. ProgramBlock returns
by loading its return address from the stack, removing its frame/stack arguments
and jumping indirectly; the caller's continuation must therefore be in RAM.
EraseBlock and Wait return normally to their caller. A RAM buffer must not
overlap the runtime code, copy reservation or stack; Flash buffers are forbidden.

Always-Flash-safe functions remain in the ordinary module. ProgramOptionByte and
EraseOptionByte call WaitForLastOperation; if their archive references select the
RAM wait routine, initialization is required even though these option operations
use RWW (RM0031 section 3.6.5 p52). Do not treat signature availability as permission
to call uninitialized RAM code.

## Section and initialization plan

- Split the five routines into a separately compiled vendor object with
  `--codeseg RAMCODE`, preserving signatures and retaining the split as a patch.
- Reserve RAMCODE at 0x0100 with maximum extent 0x0200. Ordinary DATA and
  INITIALIZED must end at or below 0x0100 whenever RAMCODE is selected.
  Preserve 0x0300-0x03ff for stack. A 64-byte fixture buffer fits in lower RAM.
- An optional platform initialization object reserves a 512-byte const load
  image in Flash. Copy exactly `l_RAMCODE` bytes from that load symbol to
  `s_RAMCODE` before any RAM API call. The assembly copy must introduce no helper.
- ASlink emits code at its RAM execution addresses. A checked post-link packing
  step copies those already-relocated bytes into the reserved Flash load image
  and removes runtime-address records from the programmable image. It must
  preserve all other Flash bytes, reject missing/overlapping/out-of-range sections
  and fail when RAM routines are selected without their load/initialization object.
  No instruction linked for a Flash address may be copied as RAM code.
- The ordinary UART-only image must neither allocate RAMCODE nor reserve the
  load image. The target-only fixture explicitly links initialization and every
  RAM routine. It remains nonprogrammable by workflow policy, even after packing.

## Caller and interrupt requirements

Initialization occurs while Flash is accessible. Disable interrupts before the
RAM-critical call and keep them disabled throughout; do not issue TRAP, enable
interrupts, or invoke callbacks during the Flash-unavailable interval. Document
the caller's responsibility to restore its prior interrupt state only after
Flash is accessible. No ISR/vector relocation is claimed.

For power control, the RAM wrapper clears EEPM before returning, then waits at
least 2.8 microseconds at the maximum 16 MHz CPU rate (RM0031 section 3.7 p52).
The final fixture must verify a sufficient instruction-count delay in RAM.
For block programming/erase, keep callers and wait/error paths in RAM until
completion and high-voltage-off conditions permit return. A timeout must not
return into potentially unavailable Flash: remain in a RAM fail-stop path.
No Flash erase/program call is made from main in the fixture; its paths are
linked and inspected only. No hardware write address is authorized by this work.

At the initial probe, task 3.2 copy/packing implementation, IT-012 valid
and negative fixtures and full ANA-002 path/budget evidence were NOT RUN.
The probe does not establish runtime stack high-water or physical Flash behavior.

## Task 3.2: implemented placement and initialization

Patch 0005-sdcc-ram-object.patch compiles the existing vendor source in two
mutually exclusive groups. stm8l15x_flash_ram.c selects the five RAM routines
with STM8L_RAM_OBJECT and SDCC's RAMCODE pragma; ordinary stm8l15x_flash.c
contains the other functions. No RAM routine is silently compiled into CODE
for SDCC, and no vendor signature changed. The wrapper includes the original
source to retain one implementation and its license notices.

platform_flash_ram_init copies exactly l_RAMCODE bytes from its 512-byte Flash
load reservation to s_RAMCODE; naked generated code uses X as count, a single
byte load/store and a decrement loop without library calls. Zero length returns
without a copy. The initialization object is a separately selectable archive
member. For a firmware that calls RAM APIs, configure with
`cmake --preset firmware -DSTM8_FLASH_RAM=ON` and explicitly call
platform_flash_ram_init before use. Merely setting the option does not initialize
RAM or authorize Flash writes.

The firmware post-link step retains firmware-raw.ihx and uses pack_stm8l_ram.py
to produce firmware.ihx. RAM consumers must link the initialization/load object;
missing load/init symbols, incomplete runtime bytes, nonzero/absent placeholder
bytes, data overlap, runtime/Flash overflow and unexpected regions are rejected.
Only the already-relocated RAMCODE bytes are moved into the load reservation.
The normal image remains Flash-only, with default memory checks unchanged.

Focused linked fixture: 317 bytes RAMCODE, 68 bytes ordinary static data
(64-byte input buffer, status bytes and link anchor), 385 allocated bytes total;
runtime code ends at 0x023d, below 0x0300. The packed image uses 582 Flash bytes
including the full 512-byte load reservation. The UART-only firmware still uses
692 Flash bytes and 6 static RAM bytes, with no selected RAM/load object.
These are intermediate measurements, not final migrated-image sizes.

IT-011 rerun passes with split Flash definitions and packing:
build/evidence/it-011-20261130T113547Z-956bca5a/summary.json. All 22 modules and
399 required APIs are covered. Vendor reproduction passes with five patches and
52 source/header files. An initial missing-EOF marker/legacy-byte serialization
failure in patch 0005 was repaired by byte-preserving regeneration; its failed
provenance log remains in build/evidence/it-011-20261130T113449Z-9a9cb94b/.

## IT-012 and ANA-002: 2026-11-30

`cmake --build --preset firmware --target check_stm8l_ram` passes with SDCC
4.2.0 #13081. Evidence: build/evidence/it-012-20261130T113825Z-9ae50947/.
The target is firmware-only and is not a native CTest dependency. The fixture
main masks interrupts, initializes RAM and only takes a RAM function address;
it never invokes any Flash operation. Do not flash even the packed fixture.

Final layout: RAMCODE 0x0100-0x023c (317 bytes), DATA 0x0001-0x0044
(68 bytes), 64-byte input buffer 0x0003-0x0042, load reservation
0x8028-0x8227. Copy length is 0x013d; load bytes reproduce the RAM-linked
instruction bytes exactly. The naked copy has no stack locals, helpers or
Flash-dependent code after Flash is made unavailable; it runs before operations.
Its count-zero guard and descending index copy exactly offsets 0 through 316.
Main and init remain in Flash at 0x8228 and 0x8236. All other Flash bytes survive
packing unchanged. SSEG starts at 0x0300; static and RAM code remain below it.

| Routine | Run address | Reviewed path |
|---|---|---|
| ram_wait_accessible | 0x0100 (local symbol) | Calls RAM wait, stores status in RAM, polls HVOFF at 0x5054 at most 65535 times. Returns only when HVOFF is set; otherwise loops forever on a RAM nop/branch. |
| ram_program_path | 0x011a | RAM buffer passed on stack; return from ProgramBlock continues in RAM, then tail-jumps to the RAM wait path. |
| ram_erase_path | 0x0130 | RAM erase call followed by RAM wait tail-call; no Flash continuation until HVOFF. |
| ram_power_path | 0x013e | EEPM set, policy sampled, EEPM cleared, 64-iteration RAM nop delay, then return. |
| FLASH_PowerRunModeConfig | 0x0158 | CR1 at 0x5050, immediate masks; all returns target RAM caller. |
| FLASH_GetPowerStatus | 0x016e | CR1/MMIO and immediate mask only. Not a readiness test. |
| FLASH_ProgramBlock | 0x0174 | Stack address arithmetic, CR2 at 0x5051, 64 RAM buffer reads and destination writes. No external helper or constant table. |
| FLASH_EraseBlock | 0x01de | Stack/address arithmetic, CR2, four destination-byte writes. No destination reads or helper. |
| FLASH_WaitForLastOperation | 0x020d | IAPSR at 0x5054; immediate masks, 16-bit timeout, return into RAM wait wrapper. |

ProgramBlock's eight-byte frame and three stack argument bytes are removed by
`ldw x,(9,sp); addw sp,#13; jp (x)`, retaining its RAM call-site return address.
Caller saved argument, call returns and local frame yield at most 16 additional
stack bytes from a normal entry into the program wrapper (including its incoming
two-byte return address). Erase has a four-byte frame; its corresponding maximum
is nine bytes. Power/wait paths are shallower. These are instruction-level bounds
for these fixtures only, not measured application stack high-water; stack remains
256 bytes and high-water is unmeasured. Interrupts must stay masked throughout,
and callers must not issue TRAP or invoke callbacks while Flash is unavailable.

The wait wrapper preserves the vendor's completion/error/timeout result in RAM.
Even a timeout cannot return merely because its counter expired: the separate
HVOFF guard must establish voltage-off, else the RAM fail-stop retains control.
The power wrapper executes at least 64 nop cycles after clearing EEPM, exceeding
2.8 us at the device maximum 16 MHz (4 us from nops alone). Its branches and
counter are in RAM. Only then can a return target reside in Flash.

No RAM function references a Flash constant, library helper or jump table. The
checker validates named dependencies against linked addresses and pins all nine
reviewed instruction streams, including absolute/indirect accesses. A changed
compiler or generated sequence requires renewed analysis, not automatic hash
updates. The program buffer, valid block number, unlocked destination, suitable
supply and interrupt masking remain caller preconditions; this is not a general
proof for arbitrary callers. Ordinary option-byte RWW calls still require RAM
initialization for their wait function, as noted above.

The disposable Flash dependency links a RAM function calling FLASH_Lock and is
rejected as an unavailable Flash dependency. A second real link places the full
RAM section at 0x0280 and is rejected for extending into the stack reservation.
Both failures are required for PASS and retained with logs/maps/assembly. Initial
harness failures (copy whitespace and negative diagnostic matching) remain as
FAIL evidence; neither required changing runtime code.

Together with IT-011 compiler/IRQ/CC checks, these results complete the static
ANA-002 review. They establish link/load and reviewed path feasibility, not
physical Flash behavior, endurance, supply safety or measured stack usage.