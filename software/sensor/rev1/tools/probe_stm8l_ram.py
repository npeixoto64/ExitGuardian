"""Establish SDCC RAM section addresses and size without executing any image."""

from datetime import datetime, timezone
import json
from pathlib import Path
import re
import subprocess
import uuid

from stm8l_vendor import ROOT


def main():
    output = ROOT / "build/evidence" / (
        "ram-probe-" + datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%SZ-")
        + uuid.uuid4().hex[:8])
    output.mkdir(parents=True, exist_ok=False)
    source = (ROOT / "third_party/stm8l/src/stm8l15x_flash.c").read_text(encoding="latin1")
    start = source.index("IN_RAM(void FLASH_PowerRunModeConfig")
    stop = source.index("#if defined (_COSMIC_) && defined (RAM_EXECUTION)", start)
    timeout = re.search(r"^#define OPERATION_TIMEOUT[^\n]+", source, re.M)
    if timeout is None:
        raise ValueError("Flash timeout definition missing")
    ram = output / "ram.c"
    ram.write_text('#include "stm8l15x.h"\n' + timeout.group() + "\n" + source[start:stop],
                   encoding="latin1")
    caller = output / "caller.c"
    caller.write_text(
        '#include "stm8l15x.h"\n'
        'volatile FLASH_PowerStatus_TypeDef power_status;\n'
        'void ram_caller(void) { FLASH_PowerRunModeConfig(FLASH_Power_IDDQ); '
        'power_status = FLASH_GetPowerStatus(); '
        'FLASH_PowerRunModeConfig(FLASH_Power_On); }\n')
    main_source = output / "main.c"
    main_source.write_text(
        '#include "stm8l15x.h"\n'
        'const uint8_t ram_load_probe[512] = {0};\n'
        'void main(void) { for (;;) { nop(); } }\n')
    flags = ["sdcc", "-mstm8", "--model-medium", "--std-c99", "--opt-code-size",
             "--stack-loc", "0x03ff", "-DSTM8L05X_LD_VL",
             "-I" + str(ROOT / "third_party/stm8l/inc"),
             "-I" + str(ROOT / "src/platform/stm8")]
    commands = []
    for name, command in (
        ("ram", flags + ["--codeseg", "RAMCODE", "-c", str(ram), "-o", str(output / "ram.rel")]),
        ("caller", flags + ["--codeseg", "RAMCODE", "-c", str(caller), "-o", str(output / "caller.rel")]),
        ("link", flags + [str(main_source), str(output / "ram.rel"), str(output / "caller.rel"),
                          "--code-loc", "0x8000", "--code-size", "0x2000", "--data-loc", "0x0001",
                          "--iram-size", "0x0400", "-Wl-bSSEG=0x0300", "-Wl-bRAMCODE=0x0100",
                          "-o", str(output / "probe.ihx")]),
    ):
        result = subprocess.run(command, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        (output / (name + ".log")).write_text(result.stdout)
        commands.append({"argv": command, "returncode": result.returncode})
        (output / "commands.json").write_text(json.dumps(commands, indent=2) + "\n")
        if result.returncode:
            raise RuntimeError(result.stdout)
    mapping = (output / "probe.map").read_text()
    print("\n".join(line for line in mapping.splitlines()
                    if any(term in line for term in ("RAMCODE", "ram_caller", "ram_load_probe", "_FLASH_"))))
    print("Evidence:", output)


if __name__ == "__main__":
    main()