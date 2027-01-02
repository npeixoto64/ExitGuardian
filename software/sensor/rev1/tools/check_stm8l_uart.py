"""Retain and check ANA-003 generated UART code; never access hardware."""

import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import re
import shlex
import shutil
import uuid

from check_stm8l_drivers import ROOT, digest, instructions
from check_firmware import check_map, read_image


def require(pattern, body, label):
    if re.search(pattern, body) is None:
        raise ValueError("Generated-code mismatch: " + label)


def check(build, output, summary):
    database = json.loads((build / "compile_commands.json").read_text())
    assembly = {}
    identities = {}
    for stem in ("uart", "stm8l15x_usart", "stm8l15x_clk", "stm8l15x_gpio",
                 "stm8l15x_syscfg", "stm8l_baud"):
        entry = next(row for row in database if Path(row["file"]).stem == stem)
        command = shlex.split(entry["command"])
        object_path = Path(entry["directory"]) / command[command.index("-o") + 1]
        source = Path(entry["file"])
        path = object_path.with_suffix(".asm")
        shutil.copy2(path, output / (stem + ".asm"))
        identities[stem] = {"source_sha256": digest(source), "assembly_sha256": digest(path),
                            "compile_command": entry["command"]}
        assembly[stem] = path.read_text()
    adapter = assembly["uart"]
    init = instructions(adapter, "platform_uart_init")
    receive = instructions(adapter, "platform_uart_receive")
    write = instructions(adapter, "platform_uart_write")
    wait = instructions(adapter, "wait_usart")
    require(r"call\s+_CLK_GetSYSCLKSource\s+dec\s+a", init, "HSI source precheck")
    require(r"btjf\s+0x50c6, #2", init, "LSE enabled precheck")
    for body, call in ((init, "CLK_GetFlagStatus"), (wait, "USART_GetFlagStatus")):
        require(r"clrw\s+x\s+decw\s+x", body, "65535 initial count")
        require(r"call\s+_" + call + r"\s+popw\s+x\s+tnz\s+a", body, "one flag query")
        require(r"decw\s+x\s+tnzw\s+x\s+jrne\s+\d+\$", body, "bounded decrement")
        if len(re.findall(r"call\s+_" + call + r"\b", body)) != 1:
            raise ValueError("Multiple readiness call sites")
    if len(re.findall(r"ld\s+a, 0x5230", receive)) != 1:
        raise ValueError("Receive must snapshot SR exactly once")
    require(r"bcp\s+a, #0x20", receive, "RXNE snapshot test")
    require(r"call\s+_USART_ReceiveData8", receive, "DR read API")
    require(r"bcp\s+a, #0x0f", receive, "four snapshot error bits")
    if receive.index("0x5230") > receive.index("call\t_USART_ReceiveData8"):
        raise ValueError("SR must precede DR")
    require(r"ldw\s+x, #0x0080\s+call\s+_wait_usart", write, "TXE wait")
    require(r"ldw\s+x, #0x0040\s+jp\s+_wait_usart", write, "final TC tail wait")
    require(r"ld\s+a, \(x\)\s+jreq", write, "empty-string exit to TC")
    require(r"ldw\s+x, #0x012c\s+call\s+_SYSCFG_REMAPPinConfig", init, "PC5/PC6 remap")
    require(r"push\s+#0xf0\s+ld\s+a, #0x20\s+ldw\s+x, #0x500a", init, "PC5 TX mode")
    require(r"push\s+#0x40\s+ld\s+a, #0x40\s+ldw\s+x, #0x500a", init, "PC6 RX mode")
    vendor_init = instructions(assembly["stm8l15x_usart"], "USART_Init")
    require(r"call\s+_stm8l_baud_divisor", vendor_init, "production baud helper")
    vendor_source = (ROOT / "third_party/stm8l/src/stm8l15x_usart.c").read_text()
    init_source = vendor_source.split("void USART_Init(", 1)[1].split("\n}", 1)[0]
    writes = re.findall(r"USARTx->(BRR[12])\s*(?:[|&])?=", init_source)
    if writes != ["BRR2", "BRR1"]:
        raise ValueError("BRR register write order changed")
    for body in (init, receive, write, wait):
        if "0x50c4" in body or "CLK_AdjustHSICalibration" in body:
            raise ValueError("Factory HSI trim must be preserved")
    adapter_source = (ROOT / "src/platform/stm8/uart.c").read_text()
    if re.search(r"0x[0-9a-fA-F]{4}|REGISTER8", adapter_source):
        raise ValueError("Local numeric register map restored")
    summary["sources"] = identities
    summary["divisor"] = 139
    summary["brr2"] = "0x0b"
    summary["brr1"] = "0x08"
    summary["arithmetic_evidence"] = "UT-005 must pass against the production helper"
    summary["flash_bytes"] = len(read_image(build / "firmware.ihx"))
    summary["static_ram_bytes"] = check_map(build / "firmware.map")
    summary["image_sha256"] = digest(build / "firmware.ihx")
    shutil.copy2(build / "firmware.ihx", output / "firmware.ihx")
    shutil.copy2(build / "firmware.map", output / "firmware.map")
    print("PASS: ANA-003 UART generated-code checks; physical UART remains NOT RUN")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=ROOT / "build/firmware-debug")
    parser.add_argument("--output-root", type=Path, default=ROOT / "build/evidence")
    args = parser.parse_args()
    identity = "ana-003-" + datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%SZ-") + uuid.uuid4().hex[:8]
    output = args.output_root.resolve() / identity
    output.mkdir(parents=True, exist_ok=False)
    summary = {"test_id": "ANA-003", "result": "FAIL", "hardware_execution": False,
               "run_id": identity}
    try:
        check(args.build_dir.resolve(), output, summary)
        summary["result"] = "PASS"
    except Exception as error:
        summary["reason"] = str(error)
        raise
    finally:
        (output / "summary.json").write_text(json.dumps(summary, indent=2) + "\n")
        print("Evidence:", output)


if __name__ == "__main__":
    main()