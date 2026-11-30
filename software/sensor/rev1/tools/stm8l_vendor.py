"""Import and reproduce the private STM8L vendor dependency."""

import argparse
import difflib
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile
import zipfile


ROOT = Path(__file__).resolve().parents[1]
ARCHIVE = ROOT / "vendor-downloads/stsw-stm8016.zip"
DESTINATION = ROOT / "third_party/stm8l"
ARCHIVE_SHA256 = "4a4fa80af59421449674266bd48f1f7638bad2cb3cb44a66e8b4eddc3d29ddf3"
PACKAGE = "STM8L15x-16x-05x-AL31-L_StdPeriph_Lib/"
DRIVER = PACKAGE + "Libraries/STM8L15x_StdPeriph_Driver/"
MODULES = (
    "adc", "beep", "clk", "dma", "exti", "flash", "gpio", "i2c", "irtim",
    "itc", "iwdg", "pwr", "rst", "rtc", "spi", "syscfg", "tim2", "tim3",
    "tim4", "usart", "wfe", "wwdg",
)


def baseline():
    archive_bytes = ARCHIVE.read_bytes()
    if hashlib.sha256(archive_bytes).hexdigest() != ARCHIVE_SHA256:
        raise ValueError("Vendor archive SHA256 mismatch")
    with zipfile.ZipFile(ARCHIVE) as archive:
        members = {
            name.removeprefix(DRIVER): name for name in archive.namelist()
            if name.startswith(DRIVER + "inc/") and name.endswith(".h")
        }
        members.update({f"src/stm8l15x_{module}.c":
                        DRIVER + f"src/stm8l15x_{module}.c" for module in MODULES})
        members.update({
            "license.pdf": PACKAGE + "MCD-ST Liberty SW License Agreement V2.pdf",
            "package-release.html": PACKAGE + "Release_Notes.html",
            "driver-release.html": DRIVER + "Release_Notes.html",
        })
        files = {}
        identities = {}
        for relative, member in sorted(members.items()):
            original = archive.read(member)
            content = (original.replace(b"\r\n", b"\n")
                       if relative.endswith((".h", ".c")) else original)
            files[relative] = content
            identities[relative] = {
                "member": member,
                "original_sha256": hashlib.sha256(original).hexdigest(),
                "baseline_sha256": hashlib.sha256(content).hexdigest(),
            }
    return files, {
        "archive_sha256": ARCHIVE_SHA256,
        "package_version": "1.6.2",
        "driver_version": "1.6.1",
        "device": "STM8L05X_LD_VL",
        "normalization": "CRLF to LF in .h and .c only, before ordered patches",
        "modules": list(MODULES),
        "files": identities,
    }


def write_files(directory, files):
    for relative, content in files.items():
        target = directory / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(content)


def source_files(directory):
    return {str(path.relative_to(directory)): path.read_bytes()
            for folder in ("inc", "src")
            for path in sorted((directory / folder).rglob("*")) if path.is_file()}


def reproduce(directory, files, series):
    write_files(directory, files)
    for name in series:
        if Path(name).name != name or not name.endswith(".patch"):
            raise ValueError("Invalid patch name")
        subprocess.run(
            ["patch", "--batch", "--forward", "--fuzz=0", "-p1",
             "-i", str(DESTINATION / "patches" / name)], cwd=directory, check=True,
        )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("import", "verify", "record"))
    parser.add_argument("--patch-name")
    args = parser.parse_args()
    files, manifest = baseline()
    manifest_path = DESTINATION / "manifest.json"
    series_path = DESTINATION / "patches/series.json"
    if args.action == "import":
        if manifest_path.exists() or any((DESTINATION / name).exists() for name in files):
            raise ValueError("Refusing to overwrite an existing vendor import")
        write_files(DESTINATION, files)
        manifest_path.write_text(json.dumps(manifest, indent=2) + "\n")
        series_path.parent.mkdir(parents=True, exist_ok=True)
        series_path.write_text("[]\n")
        print(f"Imported {len(MODULES)} source modules; {len(files)} original identities")
        return
    if json.loads(manifest_path.read_text()) != manifest:
        raise ValueError("Baseline identity manifest mismatch")
    series = json.loads(series_path.read_text())
    with tempfile.TemporaryDirectory(prefix="stm8l-reproduce-") as temporary:
        directory = Path(temporary)
        reproduce(directory, files, series)
        expected = source_files(directory)
        actual = source_files(DESTINATION)
        if args.action == "record":
            name = args.patch_name
            if not name or Path(name).name != name or not name.endswith(".patch"):
                raise ValueError("Provide a basename ending in .patch")
            patch_path = DESTINATION / "patches" / name
            if patch_path.exists() or name in series:
                raise ValueError("Refusing to overwrite a recorded patch")
            differences = []
            for relative in sorted(expected.keys() | actual.keys()):
                differences.extend(difflib.unified_diff(
                    expected.get(relative, b"").decode("latin1").splitlines(True),
                    actual.get(relative, b"").decode("latin1").splitlines(True),
                    fromfile="a/" + relative if relative in expected else "/dev/null",
                    tofile="b/" + relative if relative in actual else "/dev/null",
                ))
            if not differences:
                raise ValueError("No source changes to record")
            serialized = "".join(line if line.endswith("\n") else
                                 line + "\n\\ No newline at end of file\n"
                                 for line in differences)
            patch_path.write_bytes(serialized.encode("latin1"))
            series_path.write_text(json.dumps(series + [name], indent=2) + "\n")
            print("Recorded", name)
            return
        for relative in sorted(expected.keys() | actual.keys()):
            if expected.get(relative) != actual.get(relative):
                raise ValueError("Adapted source mismatch: " + relative)
        for relative, content in files.items():
            if not relative.startswith(("inc/", "src/")):
                if (DESTINATION / relative).read_bytes() != content:
                    raise ValueError("Vendor metadata mismatch: " + relative)
        print(f"PASS: {len(files)} baseline identities, {len(series)} patches, "
              f"{len(actual)} reproduced source/header files")


if __name__ == "__main__":
    main()