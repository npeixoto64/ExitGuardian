import argparse
from pathlib import Path
import re


def read_image(path, allow_ram=False):
    memory = {}
    base = 0
    ended = False
    for number, line in enumerate(Path(path).read_text(encoding="ascii").splitlines(), 1):
        if ended or not line.startswith(":"):
            raise ValueError(f"Invalid HEX framing at line {number}")
        record = bytes.fromhex(line[1:])
        if len(record) < 5 or len(record) != record[0] + 5 or sum(record) % 256:
            raise ValueError(f"Invalid HEX length/checksum at line {number}")
        address = int.from_bytes(record[1:3], "big")
        kind = record[3]
        payload = record[4:-1]
        if kind == 0:
            for offset, value in enumerate(payload):
                location = base + address + offset
                permitted = 0x8000 <= location < 0xA000 or (allow_ram and 0x0100 <= location < 0x0300)
                if not permitted or location in memory:
                    raise ValueError(f"Overlapping/out-of-Flash address 0x{location:06x}")
                memory[location] = value
        elif kind == 1 and not payload and address == 0:
            ended = True
        elif kind in (2, 4) and len(payload) == 2 and address == 0:
            base = int.from_bytes(payload, "big") << (4 if kind == 2 else 16)
        elif kind in (3, 5) and len(payload) == 4 and address == 0:
            pass
        else:
            raise ValueError(f"Unsupported/invalid HEX record at line {number}")
    if not ended or not all(address in memory for address in range(0x8000, 0x8004)):
        raise ValueError("Missing EOF or complete reset vector")
    return memory


def check_map(path):
    text = Path(path).read_text(encoding="ascii")
    regions = re.findall(r"^(\w+)\s+([0-9A-F]{8})\s+([0-9A-F]{8})\s+=", text, re.MULTILINE)
    if not regions:
        raise ValueError("No SDCC map regions found")
    ram = 0
    allocations = []
    for name, address_text, size_text in regions:
        address, size = int(address_text, 16), int(size_text, 16)
        if not size:
            continue
        if name in ("DATA", "INITIALIZED"):
            if not (1 <= address and address + size <= 0x300):
                raise ValueError(f"Static RAM overlaps stack budget: {name}")
            ram += size
            allocations.append((address, address + size, name))
        elif name == "RAMCODE":
            if not (0x100 <= address and address + size <= 0x300):
                raise ValueError("RAM code overlaps stack or leaves its reserved window")
            ram += size
            allocations.append((address, address + size, name))
        elif name == "SSEG":
            if not (0x300 <= address and address + size <= 0x400):
                raise ValueError("Stack marker outside reserved RAM")
        elif name in ("HOME", "GSINIT", "GSFINAL", "CONST", "INITIALIZER", "CODE"):
            if not (0x8000 <= address and address + size <= 0xA000):
                raise ValueError(f"Code region outside Flash: {name}")
        else:
            raise ValueError(f"Unexpected nonempty region: {name}")
    allocations.sort()
    for previous, current in zip(allocations, allocations[1:]):
        if previous[1] > current[0]:
            raise ValueError(f"Overlapping RAM areas: {previous[2]} and {current[2]}")
    if re.search(r"unity|fake_output|test_counter|test_controller", text, re.IGNORECASE):
        raise ValueError("Host test dependency appears in firmware map")
    return ram


def main():
    parser = argparse.ArgumentParser(description="Check STM8L051F3 firmware image and optional SDCC map")
    parser.add_argument("image", type=Path)
    parser.add_argument("--map", type=Path)
    args = parser.parse_args()
    try:
        memory = read_image(args.image)
        print(f"Flash: {len(memory)} bytes, 0x{min(memory):04X}-0x{max(memory):04X}")
        if args.map:
            print(f"Static RAM: {check_map(args.map)} bytes; 256-byte stack budget preserved")
    except (OSError, ValueError, UnicodeError) as error:
        parser.exit(1, f"Firmware check failed: {error}\n")


if __name__ == "__main__":
    main()