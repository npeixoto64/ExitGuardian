# Private STM8L peripheral dependency

STSW-STM8016 V1.6.2, driver component V1.6.1, September 30, 2014.
This dependency is for private STM8L051F3P6 development under the bundled
MCD-ST Liberty SW License Agreement V2. It is not an unrestricted open-source
dependency. Preserve the license and source notices; review permissions before
sharing or changing processor targets. See the change's implementation-review.md
for the full license review and owner decision.

`inc/` contains the vendor headers; `src/` contains the 22 device-applicable
modules. Excluded peripheral headers do not establish hardware availability.
The reviewed device/function inventory is in the active change's
device-inventory.md. Build only with `STM8L05X_LD_VL`; never include these
device headers in native application tests.

`manifest.json` records exact ZIP member names and original and normalized
baseline hashes. The only baseline normalization is CRLF to LF in C sources
and headers. License and release metadata remain byte-identical to the archive.
`patches/series.json` lists adaptations in application order. Compiler/device,
RAM and baud changes must remain separately identifiable.

From the workspace root:

```sh
python3 tools/stm8l_vendor.py verify
```

The command verifies the supplied archive SHA256, reconstructs its selected
members in a temporary directory, normalizes line endings, applies the ordered
patches with zero fuzz, and compares every resulting source/header byte with
this dependency. It also checks unchanged license/release metadata. It neither
downloads code nor accesses hardware. Requires Python 3 and `patch` once patches
exist; ordinary firmware builds use checked-in sources without reconstruction.

Maintainers can record a distinct completed adaptation with
`python3 tools/stm8l_vendor.py record --patch-name NNNN-description.patch`,
then must run `verify`. Never overwrite an existing patch to hide prior work.
The `import` action only creates a fresh baseline and refuses to overwrite
existing imported members. Project-owned documentation and tooling are outside
the vendor source patch set.

## Recorded adaptations

Six ordered patches cover SDCC compiler/ITC support, case-sensitive includes,
low-density RI reset, the separately approved I2C divider-width correction,
the SDCC RAM object split, and nearest USART divisor/BRR ordering. Verification
reproduces54 original identities and52 adapted source/header files. The Flash
wrapper includes the original source under a RAM-only selector; all22 applicable
modules and399 required public definitions are checked by IT-011.

The private project baud helper is independently authored outside this vendor
tree; no vendor code or device header is executed by native UT-005. SDCC support
is restricted to STM8 medium model and STM8L05X_LD_VL. RAM_EXECUTION is not a
qualifier-only promise: the separate RAMCODE object, checked load packing and
explicit initialization are required. See tests/support/stm8l-drivers.md and
the active change's ram-execution.md for exact commands and caller restrictions.