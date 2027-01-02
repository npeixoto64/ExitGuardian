"""IT-011 target-only driver completeness checks; never execute the images."""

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

from stm8l_vendor import MODULES, ROOT, DESTINATION
from check_stm8l_i2c import verify_i2c_packing
from pack_stm8l_ram import pack
from archive_stm8 import SPLIT_MODULES, object_layout


EXCLUDED_FUNCTIONS = {"ADC_TempSensorCmd", "SYSCFG_RITIMInputCaptureConfig"}
LINK_FLAGS = [
    "--out-fmt-ihx", "--code-loc", "0x8000", "--code-size", "0x2000",
    "--data-loc", "0x0001", "--iram-size", "0x0400", "-Wl-bSSEG=0x0300",
]


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def instructions(text, symbol):
    body = text.split("_" + symbol + ":", 1)[1]
    body = re.split(r"^_[A-Za-z]", body, maxsplit=1, flags=re.M)[0]
    return "\n".join(line.split(";", 1)[0].strip()
                     for line in body.splitlines() if line.split(";", 1)[0].strip())


def check(build, output, summary):
    commands = []

    def run(name, command, expect_failure=False):
        result = subprocess.run([str(arg) for arg in command], cwd=ROOT,
                                text=True, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT)
        (output / (name + ".log")).write_text(result.stdout)
        commands.append({"name": name, "argv": [str(arg) for arg in command],
                         "returncode": result.returncode})
        (output / "commands.json").write_text(json.dumps(commands, indent=2) + "\n")
        if (result.returncode == 0) == expect_failure:
            raise RuntimeError(f"Unexpected exit {result.returncode}: {name}; see log")
        return result.stdout

    run("provenance", ["python3", ROOT / "tools/stm8l_vendor.py", "verify"])
    run("selective-archive", ["python3", ROOT / "tests/integration/test_stm8_archive.py"])
    database = json.loads((build / "compile_commands.json").read_text())
    entries = {Path(entry["file"]).stem.removeprefix("stm8l15x_"): entry
               for entry in database if "/third_party/stm8l/src/" in entry["file"]}
    if set(entries) != set(MODULES) | {"flash_ram"}:
        raise ValueError("Compiled module list differs from the reviewed inventory")
    representative = shlex.split(entries["adc"]["command"])
    compiler = representative[0]
    flags = representative[1:representative.index("-o")]
    if "-DSTM8L05X_LD_VL" not in flags:
        raise ValueError("Required device definition missing")
    archive = build / "stm8l_drivers.lib"
    archiver = shutil.which("sdar")
    if not archiver:
        raise RuntimeError("sdar unavailable")
    summary["compiler"] = run("compiler-version", [compiler, "--version"]).strip()
    summary["archive_sha256"] = digest(archive)
    summary["manifest_sha256"] = digest(DESTINATION / "manifest.json")
    members = run("archive-members", [archiver, "-t", archive]).splitlines()
    expected_members = []
    for module in (*MODULES, "flash_ram"):
        if module not in SPLIT_MODULES:
            expected_members.append(f"stm8l15x_{module}.c.rel")
            continue
        entry = entries[module]
        command = shlex.split(entry["command"])
        source = Path(entry["directory"]) / command[command.index("-o") + 1]
        areas, definitions = object_layout(source)
        expected_members.extend(f"{source.stem}__{name}.rel"
                                for name, (area, offset) in definitions.items() if area == "CODE")
        if areas.get("CONST", 0):
            expected_members.append(f"{source.stem}__constants.rel")
    expected_members.extend(["flash_ram.c.rel", "stm8l_baud.c.rel"])
    if sorted(members) != sorted(expected_members):
        raise ValueError("Archive membership differs from the reviewed inventory")
    headers = run("preprocessed-declarations", [compiler, *flags, "-E",
                   ROOT / "tests/support/stm8l_compiler.c"])
    declared = set(re.findall(
        r"^[ \t]*(?:[A-Za-z_]\w*[ \t*]+)+([A-Z]\w+)[ \t]*"
        r"\([^;{}]*\)[ \t]*(?:__naked)?[ \t]*;", headers, re.M))
    coverage = {}
    for module in MODULES:
        expected = sorted(name for name in declared
                          if name.startswith(module.upper() + "_")
                          and name not in EXCLUDED_FUNCTIONS)
        if not expected:
            raise ValueError("No public declarations found for " + module)
        entry = entries[module]
        command = shlex.split(entry["command"])
        object_path = Path(entry["directory"]) / command[command.index("-o") + 1]
        definitions = set(re.findall(r"^S _([A-Za-z_]\w*) Def", object_path.read_text(), re.M))
        if module == "flash":
            ram_entry = entries["flash_ram"]
            ram_command = shlex.split(ram_entry["command"])
            ram_object = Path(ram_entry["directory"]) / ram_command[ram_command.index("-o") + 1]
            definitions.update(re.findall(r"^S _([A-Za-z_]\w*) Def", ram_object.read_text(), re.M))
            shutil.copy2(ram_object.with_suffix(".asm"), output / "flash-ram-driver.asm")
        missing = set(expected) - definitions
        if missing:
            raise ValueError(f"Missing compiled definitions in {module}: {sorted(missing)}")
        fixture = output / (module + ".c")
        fixture.write_text(
            '#include "stm8l15x.h"\n#include "flash_ram.h"\n'
            'typedef void (*DriverEntry)(void);\n'
            'const DriverEntry driver_entries[] = {\n'
            + "".join(f"    (DriverEntry){name},\n" for name in expected)
            + '};\nvolatile DriverEntry selected_entry;\n'
            'void main(void) { '
            + ('platform_flash_ram_init(); ' if module == "flash" else '')
            + 'selected_entry = driver_entries[0]; for (;;) { nop(); } }\n')
        ram_flags = ["-Wl-bRAMCODE=0x0100"] if module == "flash" else []
        run(module + "-link", [compiler, *flags, *LINK_FLAGS, *ram_flags, fixture, archive,
                               "-o", output / (module + ".ihx")])
        if module == "flash":
            raw = output / "flash-raw.ihx"
            shutil.copy2(output / "flash.ihx", raw)
            summary["flash_load"] = pack(raw, output / "flash.map", output / "flash.ihx")
        coverage[module] = {"expected": expected, "definitions": sorted(definitions),
                            "object_sha256": digest(object_path),
                            "image_sha256": digest(output / (module + ".ihx"))}
        shutil.copy2(object_path.with_suffix(".asm"), output / (module + "-driver.asm"))
    summary["coverage"] = coverage
    summary["i2c_packing"] = verify_i2c_packing(
        compiler, flags, output, run, DESTINATION / "src/stm8l15x_i2c.c")
    for order in ("vendor-first", "standard-first"):
        extra = ["-DSTANDARD_HEADERS_FIRST"] if order == "standard-first" else []
        run(order, [compiler, *flags, *extra, *LINK_FLAGS,
                    ROOT / "tests/support/stm8l_compiler.c", archive,
                    "-o", output / (order + ".ihx")])
        assembly = (output / (order + ".asm")).read_text()
        for handler in ("compiler_fixture_irq", "compiler_fixture_trap"):
            if not re.search(r"\biret\b", instructions(assembly, handler)):
                raise ValueError("Missing interrupt return: " + handler)
            if "int _" + handler not in assembly:
                raise ValueError("Missing vector: " + handler)
        intrinsic_body = instructions(assembly, "compiler_fixture_intrinsics")
        for instruction in ("sim", "rim", "nop", "trap", "wfi", "wfe", "halt"):
            if not re.search(r"^" + instruction + r"\s*$", intrinsic_body, re.M):
                raise ValueError("Missing intrinsic: " + instruction)
        if not re.search(r"call\s+_ITC_GetCPUCC\s+ld\s+_compiler_fixture_status\+0, a",
                         instructions(assembly, "main")):
            raise ValueError("CC result calling convention mismatch")
    cpu_body = instructions((output / "itc-driver.asm").read_text(), "ITC_GetCPUCC")
    if re.sub(r"\s+", " ", cpu_body).strip() != "push cc pop a ret":
        raise ValueError("CC reader is not the reviewed balanced naked sequence")
    negative = output / "missing-definition.lib"
    shutil.copy2(archive, negative)
    run("remove-definition", [archiver, "-ds", negative, "stm8l15x_adc.c___ADC_Init.rel"])
    failure = run("missing-definition", [compiler, *flags, *LINK_FLAGS,
                  output / "adc.c", negative, "-o", output / "negative.ihx"],
                  expect_failure=True)
    if "_ADC_Init" not in failure or "Undefined Global" not in failure:
        raise ValueError("Negative fixture failed for an unexpected reason")
    summary["negative_missing_definition"] = "PASS: linker rejected missing ADC definitions"
    print(f"PASS: {len(coverage)} modules, "
          f"{sum(len(row['expected']) for row in coverage.values())} public definitions, "
          "both header orders, CPU entries and missing-definition negative case")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=ROOT / "build/firmware")
    parser.add_argument("--output-root", type=Path, default=ROOT / "build/evidence")
    args = parser.parse_args()
    identity = "it-011-" + datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%SZ-") + uuid.uuid4().hex[:8]
    output = args.output_root.resolve() / identity
    output.mkdir(parents=True, exist_ok=False)
    summary = {"test_id": "IT-011", "result": "FAIL", "hardware_execution": False,
               "evidence": str(output), "run_id": identity}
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