"""IT-014 early link-only resource gate. Never flash or execute probe images."""

import argparse
from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import uuid

from check_firmware import check_map, read_image
from check_sensor_board import check_board, check_negatives, check_events
from check_sensor_battery import check_battery, check_negatives as check_battery_negatives
from check_sensor_battery import check_debug_battery, check_debug_negatives
from check_sensor_spi import check_spi, check_negatives as check_spi_negatives
from check_sensor_sleep import check_sleep, check_main, check_negatives as check_sleep_negatives


ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=ROOT / "build/evidence" /
                        ("sensor-resources-" + str(uuid.uuid4())))
    args = parser.parse_args()
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=False)
    summary = {
        "test_ids": ["IT-014", "ANA-001", "ANA-004", "ANA-005"],
        "scope": "early driver dependency lower bound, not complete sensor or stack high-water",
        "timestamp": datetime.now(timezone.utc).isoformat(),
        "outcome": "FAIL", "commands": [], "profiles": {},
        "source_sha256": {},
    }

    def run(name, arguments):
        result = subprocess.run(arguments, cwd=ROOT, text=True, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, timeout=120)
        log = output / (name + ".log")
        log.write_text(result.stdout)
        summary["commands"].append({"argv": arguments, "returncode": result.returncode,
                                    "log": str(log)})
        return result

    try:
        sources = [ROOT / relative for relative in ("CMakeLists.txt", "CMakePresets.json",
                   "tests/support/window_sensor_link.c", "tests/support/window_sensor_platform_probe.c",
                   "tools/check_sensor_resources.py", "tools/check_sensor_board.py",
                   "tools/check_sensor_battery.py", "tools/check_sensor_spi.py",
                   "tools/check_sensor_sleep.py",
                   "tests/integration/test_sensor_radio_recovery.c",
                   "tests/integration/test_sensor_app.c")]
        sources.extend(path for folder in ("src", "include", "cmake")
                       for path in sorted((ROOT / folder).rglob("*")) if path.is_file())
        for path in sources:
            summary["source_sha256"][str(path.relative_to(ROOT))] = hashlib.sha256(path.read_bytes()).hexdigest()
        run("compiler", ["sdcc", "--version"])
        for profile, preset in (("Release", "firmware"), ("Debug", "firmware-debug")):
            build = output / preset
            configure = run(preset + "-configure", ["cmake", "--preset", preset, "-B", str(build)])
            if configure.returncode:
                raise RuntimeError("Configuration failed: " + preset)
            linked = run(preset + "-link", ["cmake", "--build", str(build),
                                           "--target", "window_sensor_link_probe"])
            result = {"link_exit": linked.returncode, "outcome": "FAIL"}
            summary["profiles"][profile] = result
            map_path = build / "window_sensor_link_probe.map"
            if map_path.exists():
                shutil.copy2(map_path, output / (preset + ".map"))
                map_text = map_path.read_text()
                required = {"_SPI_Init", "_TIM4_TimeBaseInit",
                            "_EXTI_SetPinSensitivity", "_GPIO_Init",
                            "_CLK_SYSCLKDivConfig", "_ITC_GetCPUCC", "_identity_boot",
                            "_platform_uid_read", "_packet_encode", "_battery_millivolts",
                            "_battery_quantize", "_input_debounce_init", "_input_debounce_poll",
                            "_button_init", "_button_poll", "_button_pending",
                            "_sensor_init", "_sensor_poll", "_sensor_timed",
                            "_radio_init", "_radio_poll", "_radio_start",
                            "_platform_sensor_init", "_platform_led_set",
                            "_platform_radio_select", "_platform_radio_ready",
                            "_platform_radio_reset_pins", "_platform_inputs_snapshot",
                            "_platform_battery_start", "_platform_battery_poll",
                            "_platform_battery_cancel",
                            "_platform_inputs_rearm", "_stm8_events_pause",
                            "_stm8_events_resume", "_sensor_gdo_isr", "_sensor_reed_isr",
                            "_sensor_button_isr", "_sensor_tick_isr"}
                if profile == "Debug":
                    required.update({"_platform_uart_init", "_validation_service_poll"})
                else:
                    required.add("_ADC_Init")
                symbols = set(re.findall(r"\b_\w+\b", map_text))
                if not required <= symbols:
                    raise ValueError("Probe omitted dependencies: " + str(sorted(required - symbols)))
                result["required_symbols"] = sorted(required)
                assembly = (build / "CMakeFiles/window_sensor_link_probe.dir/src/platform/stm8/sensor_board.c.asm").read_text()
                gpio_source = (ROOT / "third_party/stm8l/src/stm8l15x_gpio.c").read_text(encoding="latin1")
                result["board_inspection"] = check_board(assembly, gpio_source, profile, map_text)
                result["board_negative_checks"] = check_negatives(assembly, gpio_source, profile, map_text)
                battery_folder = "debug" if profile == "Debug" else "stm8"
                battery_assembly = (build / ("CMakeFiles/window_sensor_link_probe.dir/src/platform/" +
                                             battery_folder + "/sensor_battery.c.asm")).read_text()
                if profile == "Debug":
                    result["battery_inspection"] = check_debug_battery(battery_assembly, map_text)
                    result["battery_negative_checks"] = check_debug_negatives(battery_assembly, map_text)
                else:
                    result["battery_inspection"] = check_battery(battery_assembly)
                    result["battery_negative_checks"] = check_battery_negatives(battery_assembly)
                spi_assembly = (build / "CMakeFiles/window_sensor_link_probe.dir/src/platform/stm8/sensor_spi.c.asm").read_text()
                result["spi_inspection"] = check_spi(spi_assembly)
                result["spi_negative_checks"] = check_spi_negatives(spi_assembly)
                regions = re.findall(r"^(\w+)\s+([0-9A-F]{8})\s+([0-9A-F]{8})\s+=",
                                     map_text, re.MULTILINE)
                areas = {name: {"address": int(address, 16), "size": int(size, 16)}
                         for name, address, size in regions}
                result["areas"] = areas
                flash_areas = ("HOME", "GSINIT", "GSFINAL", "CONST", "INITIALIZER", "CODE")
                result["flash_bytes"] = sum(area["size"] for name, area in areas.items()
                                             if name in flash_areas)
                result["flash_budget"] = 8192
                result["static_ram_bytes"] = sum(area["size"] for name, area in areas.items()
                                                  if name in ("DATA", "INITIALIZED"))
                result["stack_reservation"] = "0x0300..0x03FF; high-water unmeasured"
                try:
                    check_map(map_path)
                    result["map_bounds"] = "PASS"
                except ValueError as error:
                    result["map_bounds"] = str(error)
            if linked.returncode == 0:
                image = build / "window_sensor_link_probe.ihx"
                result["image_sha256"] = hashlib.sha256(image.read_bytes()).hexdigest()
                memory = read_image(image)
                event_assembly = (build / "CMakeFiles/window_sensor_link_probe.dir/src/platform/stm8/sensor_events.c.asm").read_text()
                result["event_inspection"] = check_events(event_assembly, map_text, memory)
                invalid_memory = dict(memory)
                invalid_memory[0x802c] = 0
                try:
                    check_events(event_assembly, map_text, invalid_memory)
                except ValueError:
                    result["vector_negative_check"] = "PASS"
                else:
                    raise ValueError("Event inspection accepted an invalid GDO vector")
                built = run(preset + "-firmware", ["cmake", "--build", str(build), "--target", "firmware"])
                if built.returncode:
                    raise RuntimeError("Firmware build failed: " + preset)
                firmware_map = build / "firmware.map"
                shutil.copy2(firmware_map, output / (preset + "-firmware.map"))
                firmware_image = build / "firmware.ihx"
                firmware_memory = read_image(firmware_image)
                firmware_ram = check_map(firmware_map)
                result["firmware"] = {"flash_bytes": len(firmware_memory), "static_ram_bytes": firmware_ram,
                                      "flash_budget": 8192, "map_bounds": "PASS",
                                      "image_sha256": hashlib.sha256(firmware_image.read_bytes()).hexdigest()}
                firmware_assembly = build / "CMakeFiles/firmware.dir/src"
                sleep_assembly = (firmware_assembly / "platform/stm8/sensor_events.c.asm").read_text()
                main_assembly = (firmware_assembly / "main.c.asm").read_text()
                step_assembly = (build / "CMakeFiles/sensor_core.dir/src/app/sensor_app.c.asm").read_text()
                result["sleep_inspection"] = check_sleep(sleep_assembly, profile)
                result["composition_inspection"] = check_main(main_assembly, step_assembly, profile)
                result["sleep_negative_checks"] = check_sleep_negatives(
                    sleep_assembly, main_assembly, step_assembly, profile)
                if result.get("map_bounds") == "PASS":
                    result["outcome"] = "PASS"
            else:
                result["reason"] = "Link failed; retained map/log must be reviewed before implementation continues"
        if all(result["outcome"] == "PASS" for result in summary["profiles"].values()):
            summary["outcome"] = "PASS"
    except (OSError, ValueError, RuntimeError, subprocess.TimeoutExpired) as error:
        summary["reason"] = str(error)
    finally:
        (output / "summary.json").write_text(json.dumps(summary, indent=2) + "\n")
    print(json.dumps({"outcome": summary["outcome"], "profiles": summary["profiles"],
                      "reason": summary.get("reason")}, indent=2))
    print("Evidence: " + str(output / "summary.json"))
    return 0 if summary["outcome"] == "PASS" else 1


if __name__ == "__main__":
    raise SystemExit(main())