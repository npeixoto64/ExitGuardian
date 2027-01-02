import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import uuid

from check_firmware import check_map, read_image
from check_profiles import check_profiles


ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description="Explicit SDCC/native build isolation checks; no hardware")
    parser.add_argument("--output", type=Path, default=ROOT / "build/evidence" / f"builds-{uuid.uuid4()}")
    args = parser.parse_args()
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=False)
    commands = []

    def command(*arguments, env=None):
        result = subprocess.run(arguments, cwd=ROOT, env=env, text=True,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=120)
        log = output / f"command-{len(commands):02d}.log"
        log.write_text(result.stdout)
        commands.append({"command": list(arguments), "exit_code": result.returncode, "log": str(log)})
        if result.returncode:
            raise RuntimeError(f"Command failed ({result.returncode}): {arguments}; see {log}")
        return result.stdout

    summary = {"test_ids": ["IT-001", "IT-002", "IT-015"],
               "requirements": ["SWR-002", "SWR-003", "SWR-030"],
               "mode": "host-build", "platform": platform.platform(), "commands": commands,
               "outcome": "FAIL"}
    try:
        for tool in ("sdcc", "gcc", "cmake", "ninja", "python3"):
            command(tool, "--version")
        sentinel = output / "sentinel"
        sentinel.mkdir()
        shutil.copyfile(ROOT / "tests/support/sdcc-sentinel.sh", sentinel / "sdcc")
        (sentinel / "sdcc").chmod(0o755)
        marker = output / "sentinel-invocations.log"
        environment = dict(os.environ, PATH=str(sentinel) + os.pathsep + os.environ["PATH"],
                           SDCC_SENTINEL_LOG=str(marker))
        command("cmake", "--preset", "host", "-B", str(output / "sentinel-host"), env=environment)
        command("cmake", "--build", str(output / "sentinel-host"), env=environment)
        command("ctest", "--test-dir", str(output / "sentinel-host"), "--output-on-failure",
                "--no-tests=error", env=environment)
        if marker.exists():
            raise ValueError("Host workflow invoked SDCC")
        summary["sentinel_invocations"] = 0
        for order in (("firmware", "host", "firmware-debug", "firmware"),
                  ("firmware-debug", "host", "firmware", "firmware-debug")):
            for preset in order:
                command("cmake", "--preset", preset, "-B", str(output / preset),
                    "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON")
                command("cmake", "--build", str(output / preset))
        for preset, compiler in (("host", "gcc"), ("firmware", "sdcc"),
                     ("firmware-debug", "sdcc")):
            cache = (output / preset / "CMakeCache.txt").read_text()
            key = "CMAKE_C_COMPILER:" if preset == "host" else "STM8_SDCC:"
            selection = next((line for line in cache.splitlines() if line.startswith(key)), None)
            if selection is None:
                raise ValueError(f"Missing compiler selection: {preset}")
            if Path(selection.split("=", 1)[1]).name != compiler:
                raise ValueError(f"Wrong compiler: {selection}")
            summary[preset + "_compiler"] = selection
        host_build = (output / "host/build.ninja").read_text()
        host_commands = json.loads((output / "host/compile_commands.json").read_text())
        host_sources = {str(Path(entry["file"]).resolve().relative_to(ROOT))
                        for entry in host_commands}
        for source in host_sources:
            if (source.startswith("third_party/stm8l/") or source == "src/main.c"
                    or (source.startswith("src/platform/stm8/")
                        and source != "src/platform/stm8/stm8l_baud.c")):
                raise ValueError("Host build includes device composition: " + source)
        for entry in host_commands:
            if "STM8L05X_LD_VL" in entry["command"] or "third_party/stm8l" in entry["command"]:
                raise ValueError("Host compile includes ST device definitions or headers")
        if "build check_stm8l_" in host_build or "stm8l_archive_probe" in host_build:
            raise ValueError("Target-only fixtures appear in the host build")
        summary["host_sources"] = sorted(host_sources)
        summary["host_device_sources"] = 0
        summary["host_target_fixture_dependencies"] = 0
        summary["profiles"] = check_profiles(output / "firmware", output / "firmware-debug")
        image = output / "firmware/firmware.ihx"
        summary["flash_bytes"] = len(read_image(image))
        summary["static_ram_bytes"] = check_map(output / "firmware/firmware.map")
        summary["firmware_sha256"] = hashlib.sha256(image.read_bytes()).hexdigest()
        summary["source_sha256"] = {
            str(path.relative_to(ROOT)): hashlib.sha256(path.read_bytes()).hexdigest()
            for folder in ("src", "include", "cmake") for path in sorted((ROOT / folder).rglob("*"))
            if path.is_file()
        }
        summary["outcome"] = "PASS"
    except (OSError, ValueError, RuntimeError, subprocess.TimeoutExpired) as error:
        summary["reason"] = str(error)
    finally:
        (output / "summary.json").write_text(json.dumps(summary, indent=2) + "\n")
    print(f"{summary['outcome']}: {output / 'summary.json'}")
    if summary["outcome"] != "PASS":
        print(summary["reason"])
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())