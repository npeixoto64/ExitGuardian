"""IT-015 build-profile checks; no flashing or serial access."""

import argparse
import hashlib
import json
from pathlib import Path
import re
import shlex

from check_firmware import check_map, read_image


ROOT = Path(__file__).resolve().parents[1]
UART_SOURCES = {
    "src/platform/stm8/output.c", "src/platform/stm8/uart.c",
    "src/app/validation_service.c", "src/app/validation_log.c",
}
UART_SYMBOLS = re.compile(r"_(?:platform_uart_\w+|USART_\w+|validation_\w+|counter_\w+|controller_\w+)\b")


def cache_values(build):
    values = {}
    for line in (build / "CMakeCache.txt").read_text().splitlines():
        if line and not line.startswith(("#", "//")) and "=" in line:
            key, value = line.split("=", 1)
            values[key.split(":", 1)[0]] = value
    return values


def compile_policy(entry):
    arguments = shlex.split(entry["command"])
    output = arguments.index("-o")
    del arguments[output:output + 2]
    return [value for value in arguments
            if not value.startswith("-DSTM8_UART_ENABLED=")]


def compare_policies(release, debug):
    for source in release.keys() & debug.keys():
        if compile_policy(release[source]) != compile_policy(debug[source]):
            raise ValueError("Profile compiler policy differs: " + source)
    if (set(debug) - set(release) != UART_SOURCES | {"src/platform/debug/sensor_battery.c"} or
            set(release) - set(debug) != {"src/platform/stm8/sensor_battery.c"}):
        raise ValueError("Profile source difference must be UART dependencies and battery adapter")


def check_profiles(release, debug):
    profiles = {}
    databases = {}
    caches = {}
    for profile, build in (("Release", release), ("Debug", debug)):
        cache = cache_values(build)
        caches[profile] = cache
        if cache["CMAKE_BUILD_TYPE"] != profile:
            raise ValueError("Wrong profile in " + str(build))
        for key in ("CMAKE_C_FLAGS_RELEASE", "CMAKE_C_FLAGS_DEBUG",
                    "CMAKE_EXE_LINKER_FLAGS_RELEASE", "CMAKE_EXE_LINKER_FLAGS_DEBUG"):
            if cache.get(key) != "":
                raise ValueError("Unexpected implicit profile flags: " + key)
        metadata = json.loads((build / "firmware-profile.json").read_text())
        if metadata != {"profile": profile, "uart_enabled": profile == "Debug"}:
            raise ValueError("Incorrect profile metadata")
        entries = json.loads((build / "compile_commands.json").read_text())
        database = {str(Path(entry["file"]).relative_to(ROOT)): entry for entry in entries}
        databases[profile] = database
        macro = "-DSTM8_UART_ENABLED=" + ("1" if profile == "Debug" else "0")
        if macro not in shlex.split(database["src/main.c"]["command"]):
            raise ValueError("Wrong UART selection")
        symbols = UART_SYMBOLS.findall((build / "firmware.map").read_text())
        if profile == "Release" and symbols:
            raise ValueError("Production links UART/smoke dependencies: " + str(symbols))
        if profile == "Debug" and not {"_platform_uart_init", "_validation_service_poll"} <= set(symbols):
            raise ValueError("Validation lacks UART/smoke service")
        image = build / "firmware.ihx"
        profiles[profile] = {
            "build_dir": str(build), "flash_bytes": len(read_image(image)),
            "static_ram_bytes": check_map(build / "firmware.map"),
            "sha256": hashlib.sha256(image.read_bytes()).hexdigest(),
            "uart_symbols": sorted(set(symbols)),
        }
    for key in ("STM8_SDCC", "STM8_SDAR", "CMAKE_C_FLAGS", "CMAKE_EXE_LINKER_FLAGS"):
        if caches["Release"][key] != caches["Debug"][key]:
            raise ValueError("Profile toolchain/linker policy differs: " + key)
    compare_policies(databases["Release"], databases["Debug"])
    negative = {source: dict(entry) for source, entry in databases["Debug"].items()}
    negative["src/main.c"]["command"] += " --debug"
    try:
        compare_policies(databases["Release"], negative)
    except ValueError:
        profiles["flag_difference_negative"] = "PASS"
    else:
        raise ValueError("Compiler flag negative was not rejected")
    negative = dict(databases["Debug"])
    del negative["src/platform/debug/sensor_battery.c"]
    try:
        compare_policies(databases["Release"], negative)
    except ValueError:
        profiles["battery_selection_negative"] = "PASS"
    else:
        raise ValueError("Missing Debug battery adapter was not rejected")
    return profiles


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--release", type=Path, default=ROOT / "build/firmware")
    parser.add_argument("--debug", type=Path, default=ROOT / "build/firmware-debug")
    args = parser.parse_args()
    print(json.dumps(check_profiles(args.release.resolve(), args.debug.resolve()), indent=2))


if __name__ == "__main__":
    main()