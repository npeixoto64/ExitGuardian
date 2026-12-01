"""Profile-aware firmware image identity for validation preflight; no serial or flash access."""

from dataclasses import asdict, dataclass
import hashlib
import json
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[2]
BUILD_DIRECTORIES = (ROOT / "build/firmware", ROOT / "build/firmware-debug")
PROFILES = {"Release": False, "Debug": True}
SHA256 = re.compile(r"[0-9a-f]{64}")
UART_SYMBOL = re.compile(r"\b_platform_uart_init\b")


class ImageIdentityError(ValueError):
    pass


@dataclass(frozen=True)
class ImageIdentity:
    sha256: str
    profile: str
    uart_enabled: bool
    path: str


def identify_image(path):
    image = Path(path)
    try:
        data = image.read_bytes()
        metadata = json.loads(image.with_name("firmware-profile.json").read_text(encoding="utf-8"))
    except (OSError, ValueError) as error:
        raise ImageIdentityError(f"Image or profile metadata unreadable: {error}") from error
    if not data:
        raise ImageIdentityError("Image is empty")
    profile = metadata.get("profile") if isinstance(metadata, dict) else None
    if profile not in PROFILES or metadata.get("uart_enabled") is not PROFILES[profile]:
        raise ImageIdentityError("Profile metadata is missing or inconsistent")
    map_path = image.with_suffix(".map")
    if map_path.is_file():
        try:
            has_uart = UART_SYMBOL.search(map_path.read_text(encoding="ascii", errors="replace")) is not None
        except OSError as error:
            raise ImageIdentityError(f"Map unreadable: {error}") from error
        if has_uart is not PROFILES[profile]:
            raise ImageIdentityError("Profile metadata disagrees with the linked UART symbols")
    return ImageIdentity(hashlib.sha256(data).hexdigest(), profile, PROFILES[profile],
                         str(image.resolve()))


def resolve_identity(image=None, firmware_id=None, directories=BUILD_DIRECTORIES):
    if image:
        return identify_image(image)
    if not firmware_id:
        return None
    wanted = firmware_id.lower()
    if not SHA256.fullmatch(wanted):
        raise ImageIdentityError("Firmware identifier is not a SHA-256 checksum; pass --image")
    for directory in directories:
        candidate = Path(directory) / "firmware.ihx"
        try:
            if candidate.is_file() and hashlib.sha256(candidate.read_bytes()).hexdigest() == wanted:
                return identify_image(candidate)
        except OSError:
            continue
    raise ImageIdentityError("No built image matches the checksum")


if __name__ == "__main__":
    try:
        print(json.dumps(asdict(identify_image(sys.argv[1])), indent=2))
    except (IndexError, ImageIdentityError) as error:
        print(f"Image profile unknown: {error}", file=sys.stderr)
        raise SystemExit(1)
