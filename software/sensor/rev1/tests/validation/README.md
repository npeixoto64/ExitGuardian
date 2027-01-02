# Target validation

This suite requires an actual STM8L051F3P6 and a verified UART-enabled image.
The current firmware implements SVT-001; older pre-UART builds do not. Missing
equipment, wiring/baud configuration, serial access, or compatible firmware
means NOT RUN. Never treat a simulated host result as target validation.

## Prerequisites and procedure

1. Build the Debug (validation) image with `cmake --preset firmware-debug` and
	 `cmake --build --preset firmware-debug`. The default Release image has no UART
	 and cannot run SVT-001. Record `sha256sum build/firmware-debug/firmware.ihx`
	 and source/build identity. Verify that this image is actually flashed; a
	 successful build does not update the board. A production, pre-UART or
	 unidentifiable image means NOT RUN before the serial port is opened.
2. Verify target supply and UART voltage compatibility, board TX/RX/GND wiring,
	 configured baud, and ST-Link V2 SWIM wiring. Confirmed configuration: internal
	 HSI (firmware sets nominal 16 MHz), PC5 TX -> adapter RX, PC6 RX <- adapter TX,
	 common GND, 115200 8-N-1 without flow control. PC5/PC6 are not specified as
	 5-V-tolerant in the datasheet; do not assume the adapter's levels are safe.
3. Ensure the serial node is visible inside the container with read/write
	 permission. USB passthrough alone does not guarantee `/dev/ttyUSB*` access;
	 map the specific device in your container configuration if necessary. Do not
	 broaden privileges just to run host tests. Close competing serial monitors.
	 The observed FT232 is assigned ttyUSB0 by the host but was not exposed inside
	 the container. Map `--device=/dev/ttyUSB0:/dev/ttyUSB0` in devcontainer runArgs
	 and rebuild if still needed; recheck the actual device name after reconnecting.
4. If needed, explicitly program the verified compatible image with
	 `bash tools/flash.sh <image.ihx>`. The helper checks Intel HEX bounds before
	 invoking `stm8flash -c stlinkv2 -p stm8l051f3 -s flash -w <image.ihx>`.
	 This selector was confirmed with the installed tool's `-l` list. Preserve the
	 flash log; flashing is never a build/test dependency.
5. Reset/quiesce the target. Install the pinned serial dependency using the root
	 README's virtual-environment steps and run:

```sh
.venv/bin/python tests/validation/runner.py --test-id SVT-001 \
	--port <verified-device> --baud 115200 --timeout 5 \
	--image build/firmware-debug/firmware.ihx --output build/evidence/<unique-run>
```

The runner identifies `--image` before touching the port: it reads the adjacent
`firmware-profile.json` (Release or Debug) and cross-checks the adjacent map for
the UART symbols. A Release image, missing or inconsistent metadata, or an empty
image gives NOT RUN (exit 2) with no serial traffic. `--firmware-id <sha256>` is
accepted instead only if it equals the checksum of an image in `build/firmware`
or `build/firmware-debug`. The summary records the SHA-256 and profile. The image
argument asserts what you flashed; the runner cannot read the board back.

The output directory must not already exist. Omitting `--output` chooses a UUID
under `build/evidence/`. Preserve `summary.json` and `uart.jsonl` together with
hardware/wiring details and the flash/build evidence. `uart.jsonl` stores UTC
timestamps, TX/RX direction and exact bytes as hex, including malformed input.

## Protocol and outcomes

- 8-N-1, no flow control, explicit positive baud. The runner clears queued input
	then sends `RUN:SVT-001\n`; one outstanding request, no retries.
- Accept `TEST:SVT-001:PASS\n` or `TEST:SVT-001:FAIL:<reason>\n`. CRLF is
	tolerated. IDs contain ASCII letters, digits and hyphens; reason is nonempty
	printable ASCII with no CR/LF. Colons in the reason are literal, not escapes.
- Firmware sends `LOG:START\n` once after successful initialization, without
	waiting for a command. Open the serial monitor before resetting the board
	to observe it.
- Debug messages use `LOG:`. Wrong IDs, malformed bytes and incomplete records
	cannot pass. Lines longer than 256 bytes before LF are discarded through LF.
- The overall monotonic deadline defaults to 5 seconds and includes the write.
	Unrelated input cannot reset it. Transcripts are capped at 1 MiB; reaching the
	cap fails. Acceptance requires termination within deadline plus 1 second.
- Exit 0: PASS and complete evidence. Exit 1: a started FAIL, including target
	failure, timeout, transport loss, or transcript cap. Exit 2: NOT RUN because
	hardware settings/device/dependency are unavailable before start. Exit 3:
	invalid arguments, runner/configuration errors, or evidence-write failure.
	Existing evidence is never overwritten. Missing fields are null/unknown, not
	fabricated. A runner error is not a target pass.
- The simple protocol cannot identify a delayed response from an earlier
	external invocation with the same ID. Reset/quiescence and exclusive serial
	access are prerequisites. Do not run overlapping attempts.

The target command parser uses constant memory and rejects any extra command
bytes, malformed data or wrong ID through LF. It accepts LF or one trailing CR
then LF. Receive errors discard through a subsequent newline; after an errored
newline, another delimiter may be needed before retrying manually. The target
runs the real counter smoke check before PASS. This checks the command path and
basic counter behavior, not all board peripherals. Startup and TX waits have
finite polling limits; initialization/TX failure makes main stop until reset.
No automatic retry, unsolicited PASS, timer or interrupt handler is included.
The 256-byte response limit above belongs to the PC runner, not a target buffer.

SVT-001 maps to SWR-006, SWR-009 and SWR-011. PASS requires an actual target response
before the deadline, exit 0 and complete real-mode evidence. Missing prerequisites
are NOT RUN. Host tests use injected transport and explicitly label reports
`simulated`; they do not count as SVT evidence.

## Observation cases SVT-002..007

These cases have no target-side TEST reply and no RUN command; `runner.py` refuses them
(exit 3). `observe.py` judges operator/instrument evidence against the approved criteria in
`cases.json` and, for the Debug image only, passively captures the UART (never writes).

```sh
.venv/bin/python tests/validation/observe.py --test-id SVT-003 \
	--image build/firmware-debug/firmware.ihx --measurements <dir>/measurements.json \
	--port <verified-device> --baud 115200 --output build/evidence/<unique-run>
```

- The image profile is identified first (as for SVT-001). Cases needing another profile
  (SVT-002/005/006 are Release only) report NOT RUN. A Release image or a case marked
  `absent` rejects `--port` (exit 3): production has no UART and must stay silent.
- Capture is a fixed deadline from the start (`capture_seconds`, may be shortened, never
  extended); LOG traffic cannot renew it. Lines over 256 bytes are discarded; LOG lines
  must match `LOG:TX:<10 uppercase hex>:EVENT=<cause>` with consistent fields. Any
  `TEST:` line during a capture is a FAIL. LOG lines never produce a pass by themselves.
- `measurements.json`: `equipment` (named list), optional `stimuli`, and `checks` keyed by
  check id. Each entry needs `value`, `unit` (where the check has one), a declared
  `instrument` (or `inspection`), `calibration`, `captured_at` and `raw_files` that exist
  beside the JSON (SHA-256 recorded). RF power also needs `conditions` (`supply_v`,
  `temperature_c`, `measurement_point`). Log checks carry the expected `{cause, payload}`
  list instead.
- Check outcomes: PASS or FAIL against the criterion; NOT RUN for a missing or incomplete
  measurement or capture; BLOCKED for a missing approved criterion. The case outcome is the
  first of FAIL, BLOCKED, NOT RUN, else PASS. Exit codes 0, 1, 2 and 4; 3 for runner errors.
- Evidence (`summary.json`, `uart.jsonl`) records IDs, command, image hash and profile,
  a digest of the sources, tool versions, serial settings, equipment, stimuli, tolerances,
  per-check results and raw-file hashes. Host tests use simulated captures and are not SVT
  evidence; a PASS needs real instrument files from the real target.
