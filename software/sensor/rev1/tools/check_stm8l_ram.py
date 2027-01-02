"""IT-012: link and inspect RAM paths without executing or flashing them."""

import argparse
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import uuid

from check_firmware import check_map, read_image
from check_stm8l_drivers import LINK_FLAGS, ROOT, digest, instructions
from pack_stm8l_ram import layout, pack


RAM_APIS = {
    "FLASH_PowerRunModeConfig", "FLASH_GetPowerStatus", "FLASH_ProgramBlock",
    "FLASH_EraseBlock", "FLASH_WaitForLastOperation",
}
RAM_CALLERS = {"ram_program_path", "ram_erase_path", "ram_power_path"}


def inspect_paths(mapping, assemblies):
    start, size, load = layout(mapping)
    symbols = {name: int(address, 16) for address, name in re.findall(
        r"^\s+([0-9A-F]{8})\s+(_\w+)\s", mapping.read_text(), re.M)}
    for name in RAM_APIS | RAM_CALLERS:
        if not start <= symbols["_" + name] < start + size:
            raise ValueError("Execution outside RAM: " + name)
    buffer = symbols["_ram_program_buffer"]
    if not 1 <= buffer <= 0x100 - 64:
        raise ValueError("Program input buffer is not entirely in lower RAM")
    fingerprints = {}
    dependencies = set()
    for assembly in assemblies:
        text = assembly.read_text()
        area = None
        for line in text.splitlines():
            line = line.split(";", 1)[0].strip()
            if line.startswith(".area "):
                area = line.split()[1]
            if area != "RAMCODE":
                continue
            for name in re.findall(r"\b_[A-Za-z]\w*", line):
                if name not in symbols:
                    if name == "_ram_wait_accessible":
                        continue
                    raise ValueError("Unresolved RAM dependency: " + name)
                address = symbols[name]
                dependencies.add(name)
                if not 1 <= address < start + size:
                    raise ValueError("Unavailable Flash dependency: " + name)
            if re.match(r"(?:call|callf|jp|jpf)\s+\(", line):
                if line != "jp\t(x)" and re.sub(r"\s+", " ", line) != "jp (x)":
                    raise ValueError("Unreviewed indirect control transfer: " + line)
        for name in RAM_APIS | RAM_CALLERS | {"ram_wait_accessible"}:
            if "_" + name + ":" in text:
                body = instructions(text, name).split(".area", 1)[0].strip()
                fingerprints[name] = hashlib.sha256(
                    re.sub(r"\s+", " ", body).encode()).hexdigest()
    if set(fingerprints) != RAM_APIS | RAM_CALLERS | {"ram_wait_accessible"}:
        raise ValueError("Incomplete RAM function review coverage")
    driver = assemblies[0].read_text()
    program = re.sub(r"\s+", " ", instructions(driver, "FLASH_ProgramBlock"))
    if "ldw x, (9, sp) addw sp, #13 jp (x)" not in program:
        raise ValueError("ProgramBlock indirect return no longer matches the reviewed ABI")
    return {"dependencies": sorted(dependencies), "instruction_sha256": fingerprints,
            "buffer_start": buffer, "buffer_bytes": 64, "load_start": load}


def check(build, output, summary):
    commands = []

    def run(name, command):
        result = subprocess.run([str(arg) for arg in command], cwd=ROOT,
                                text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        (output / (name + ".log")).write_text(result.stdout)
        commands.append({"name": name, "argv": [str(arg) for arg in command],
                         "returncode": result.returncode})
        (output / "commands.json").write_text(json.dumps(commands, indent=2) + "\n")
        if result.returncode:
            raise RuntimeError("Command failed: " + name)
        return result.stdout

    database = json.loads((build / "compile_commands.json").read_text())
    entry = next(row for row in database if row["file"].endswith("/stm8l15x_flash_ram.c"))
    command = shlex.split(entry["command"])
    compiler, flags = command[0], command[1:command.index("-o")]
    driver_object = Path(entry["directory"]) / command[command.index("-o") + 1]
    driver_asm = output / "driver.asm"
    shutil.copy2(driver_object.with_suffix(".asm"), driver_asm)
    archive = build / "stm8l_drivers.lib"
    summary["compiler"] = run("compiler-version", [compiler, "--version"]).strip()
    summary["archive_sha256"] = digest(archive)
    run("provenance", ["python3", ROOT / "tools/stm8l_vendor.py", "verify"])
    callers = output / "callers.rel"
    run("compile-callers", [compiler, *flags, "-c", ROOT / "tests/support/stm8l_ram_paths.c",
                            "-o", callers])
    image = output / "fixture.ihx"
    run("link", [compiler, *flags, *LINK_FLAGS, "-Wl-bRAMCODE=0x0100",
                 ROOT / "tests/support/stm8l_ram_main.c", callers, archive, "-o", image])
    mapping = image.with_suffix(".map")
    assemblies = [driver_asm, callers.with_suffix(".asm")]
    summary["paths"] = inspect_paths(mapping, assemblies)
    reviewed = json.loads((ROOT / "tests/support/stm8l-ram-review.json").read_text())
    if summary["paths"]["instruction_sha256"] != reviewed:
        raise ValueError("RAM instructions changed: repeat ANA-002 review before updating fingerprints")
    summary["packing"] = pack(image, mapping, output / "packed.ihx")
    summary["allocated_ram_bytes"] = check_map(mapping)
    summary["flash_bytes"] = len(read_image(output / "packed.ihx"))
    main_body = instructions(image.with_suffix(".asm").read_text(), "main")
    if not re.search(r"sim\s+call\s+_platform_flash_ram_init", main_body):
        raise ValueError("Initialization is not preceded by interrupt masking")
    if re.search(r"(?:call|jp)\s+_(?:ram_|FLASH_)", main_body):
        raise ValueError("Link-only fixture invokes a Flash operation")
    init_entry = next(row for row in database if row["file"].endswith("/stm8/flash_ram.c"))
    init_command = shlex.split(init_entry["command"])
    init_object = Path(init_entry["directory"]) / init_command[init_command.index("-o") + 1]
    shutil.copy2(init_object.with_suffix(".asm"), output / "initialization.asm")
    copy_body = instructions((output / "initialization.asm").read_text(), "platform_flash_ram_init")
    expected_copy = (
        ".globl s_RAMCODE .globl l_RAMCODE ldw x,#l_RAMCODE tnzw x jreq 00002$ "
        "00001$: ld a,(_platform_flash_ram_load - 1,x) ld (s_RAMCODE - 1,x),a "
        "decw x jrne 00001$ 00002$: ret")
    normalized_copy = re.sub(r"\s+", " ", copy_body.split(".area", 1)[0]).strip()
    if re.sub(r"\s+", "", normalized_copy) != re.sub(r"\s+", "", expected_copy):
        raise ValueError("Copy routine differs from the reviewed bounded assembly")
    negative_source = output / "flash-dependency.c"
    negative_source.write_text(
        '#include "stm8l15x.h"\n#pragma codeseg RAMCODE\n'
        'void forbidden_flash_dependency(void) { FLASH_Lock(FLASH_MemType_Program); }\n')
    negative_object = output / "bad-caller.rel"
    run("compile-flash-dependency", [compiler, *flags, "-c", negative_source,
                                    "-o", negative_object])
    negative_image = output / "bad-dependency.ihx"
    run("link-flash-dependency", [compiler, *flags, *LINK_FLAGS, "-Wl-bRAMCODE=0x0100",
                                 ROOT / "tests/support/stm8l_ram_main.c", callers,
                                 negative_object, archive, "-o", negative_image])
    try:
        inspect_paths(negative_image.with_suffix(".map"),
                      [*assemblies, negative_object.with_suffix(".asm")])
    except ValueError as error:
        if "Unavailable Flash dependency: _FLASH_Lock" not in str(error):
            raise
        summary["negative_flash_dependency"] = str(error)
    else:
        raise ValueError("Unavailable-Flash negative fixture was accepted")
    overlap = output / "stack-overlap.ihx"
    run("link-stack-overlap", [compiler, *flags, *LINK_FLAGS, "-Wl-bRAMCODE=0x0280",
                               ROOT / "tests/support/stm8l_ram_main.c", callers,
                               archive, "-o", overlap])
    try:
        check_map(overlap.with_suffix(".map"))
    except ValueError as error:
        if "RAM code overlaps stack" not in str(error):
            raise
        summary["negative_stack_overlap"] = str(error)
    else:
        raise ValueError("Stack-overlap negative fixture was accepted")
    summary["source_sha256"] = {name: digest(ROOT / name) for name in (
        "tests/support/stm8l_ram_main.c", "tests/support/stm8l_ram_paths.c",
        "src/platform/stm8/flash_ram.c", "third_party/stm8l/src/stm8l15x_flash.c")}
    summary["image_sha256"] = digest(output / "packed.ihx")
    print("PASS: RAM load/run/copy, complete linked paths and both negative fixtures")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=ROOT / "build/firmware")
    parser.add_argument("--output-root", type=Path, default=ROOT / "build/evidence")
    args = parser.parse_args()
    identity = "it-012-" + datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%SZ-") + uuid.uuid4().hex[:8]
    output = args.output_root.resolve() / identity
    output.mkdir(parents=True, exist_ok=False)
    summary = {"test_id": "IT-012", "result": "FAIL", "hardware_execution": False,
               "evidence": str(output), "run_id": identity, "stack_high_water": "unmeasured"}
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