"""Pack RAM-linked code into its reserved Flash load image, preserving relocations."""

import argparse
import hashlib
from pathlib import Path
import re

from check_firmware import check_map, read_image


def layout(mapping):
    text = mapping.read_text()
    match = re.search(r"^RAMCODE\s+([0-9A-F]{8})\s+([0-9A-F]{8})\s+=", text, re.M)
    if match is None or int(match[2], 16) == 0:
        return None
    start, size = int(match[1], 16), int(match[2], 16)
    load = re.search(r"^\s+([0-9A-F]{8})\s+_platform_flash_ram_load\b", text, re.M)
    init = re.search(r"^\s+([0-9A-F]{8})\s+_platform_flash_ram_init\b", text, re.M)
    if load is None or init is None:
        raise ValueError("RAM routines require platform_flash_ram_init and its load reservation")
    address = int(load[1], 16)
    if start != 0x100 or not 0 < size <= 512 or not 0x8000 <= address <= 0xA000 - 512:
        raise ValueError("RAM/load region violates the configured bounds")
    check_map(mapping)
    for name, position, length in re.findall(
            r"^(DATA|INITIALIZED)\s+([0-9A-F]{8})\s+([0-9A-F]{8})\s+=", text, re.M):
        if int(length, 16) and int(position, 16) + int(length, 16) > 0x100:
            raise ValueError("Static data exceeds the lower-RAM reservation: " + name)
    return start, size, address


def write_image(path, memory):
    records = []
    addresses = sorted(memory)
    while addresses:
        start = addresses[0]
        count = 1
        while count < min(16, len(addresses)) and addresses[count] == start + count:
            count += 1
        record = bytes([count, start >> 8, start & 255, 0]) + bytes(
            memory[address] for address in addresses[:count])
        records.append(":" + (record + bytes([-sum(record) & 255])).hex().upper())
        del addresses[:count]
    path.write_text("\n".join(records) + "\n:00000001FF\n")


def pack(image, mapping, destination):
    sections = layout(mapping)
    if sections is None:
        read_image(image)
        if destination != image:
            destination.write_bytes(image.read_bytes())
        return {"ram_bytes": 0}
    start, size, load = sections
    memory = read_image(image, allow_ram=True)
    if any(address not in memory for address in range(start, start + size)):
        raise ValueError("Missing linked runtime bytes")
    if any(address not in memory or memory[address] != 0 for address in range(load, load + 512)):
        raise ValueError("Missing or nonzero reserved Flash load image")
    runtime = bytes(memory.pop(address) for address in range(start, start + size))
    if any(address < 0x8000 for address in memory):
        raise ValueError("Unexpected initialized RAM outside RAMCODE")
    memory.update({load + offset: value for offset, value in enumerate(runtime)})
    write_image(destination, memory)
    final = read_image(destination)
    if bytes(final[load + offset] for offset in range(size)) != runtime:
        raise ValueError("RAM load image does not reproduce linked runtime code")
    return {"ram_start": start, "ram_bytes": size, "load_start": load,
            "runtime_sha256": hashlib.sha256(runtime).hexdigest()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path)
    parser.add_argument("--map", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    if args.image.resolve() == args.output.resolve():
        parser.error("Keep the raw linked image separate from the packed image")
    print(pack(args.image, args.map, args.output))


if __name__ == "__main__":
    main()