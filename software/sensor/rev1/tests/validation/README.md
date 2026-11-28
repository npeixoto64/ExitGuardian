# Target validation

This suite requires an actual STM8L051F3P6 and a verified UART-enabled image.
The current firmware implements SVT-001; older pre-UART builds do not. Missing
equipment, wiring/baud configuration, serial access, or compatible firmware
means NOT RUN. Never treat a simulated host result as target validation.

## Prerequisites and procedure

1. Build with `cmake --preset firmware` and `cmake --build --preset firmware`.
	 Record `sha256sum build/firmware/firmware.ihx` and source/build identity. Verify
	 that this UART-enabled image is actually flashed; a successful build does not
	 update the board. An unknown or pre-UART image means NOT RUN before invocation.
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
	--firmware-id <image-checksum> --output build/evidence/<unique-run>
```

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