"""Build a function-granular archive from reviewed SDCC STM8 driver objects."""

import argparse
from pathlib import Path
import re
import subprocess
import tempfile


SPLIT_MODULES = frozenset(('adc', 'clk', 'exti', 'gpio', 'itc', 'spi',
                           'syscfg', 'tim4', 'usart'))
FLASH_AREAS = frozenset(('CODE', 'CONST'))


def object_layout(path):
    areas = {}
    definitions = {}
    current = None
    for line in path.read_text().splitlines():
        area = re.fullmatch(r'A (\w+) size ([0-9A-F]+) flags ([0-9A-F]+) addr ([0-9A-F]+)', line)
        if area:
            current = area[1]
            areas[current] = int(area[2], 16)
            if areas[current] and (int(area[3], 16) or int(area[4], 16)):
                raise ValueError(f'Unsupported absolute/overlay area in {path}')
        symbol = re.fullmatch(r'S (_\w+) Def([0-9A-F]+)', line)
        if symbol and current:
            definitions[symbol[1]] = (current, int(symbol[2], 16))
    return areas, definitions


def split_object(source, destination, assembler):
    areas, definitions = object_layout(source)
    if any(size and area not in FLASH_AREAS for area, size in areas.items()):
        raise ValueError(f'Initialization/RAM areas require explicit handling: {source}')
    sections = {area: [] for area in FLASH_AREAS}
    current = None
    for raw in source.with_suffix('.asm').read_text().splitlines():
        line = raw.split(';', 1)[0].strip()
        area = re.match(r'\.area (\w+)', line)
        if area:
            current = area[1]
        elif line and current in sections:
            sections[current].append(line)
    code = sections['CODE']
    starts = [(index, line[:-1]) for index, line in enumerate(code)
              if re.fullmatch(r'_\w+:', line)]
    expected = {name for name, (area, offset) in definitions.items() if area == 'CODE'}
    if not starts or starts[0][0] != 0 or {name for index, name in starts} != expected:
        raise ValueError(f'Unrecognized private code/function layout: {source}')
    chunks = []
    for position, (start, name) in enumerate(starts):
        end = starts[position + 1][0] if position + 1 < len(starts) else len(code)
        chunks.append((name, 'CODE', code[start:end]))
    if sections['CONST']:
        chunks.append(('constants', 'CONST', sections['CONST']))
    outputs = []
    actual_definitions = {}
    actual_sizes = {area: 0 for area in FLASH_AREAS}
    for name, area, lines in chunks:
        text = '\n'.join(lines) + '\n'
        labels = set(re.findall(r'^(\w+\$?):', text, re.M))
        local_references = set(re.findall(r'\b\d+\$', text))
        if local_references - labels:
            raise ValueError(f'Cross-function local labels in {source}: {name}')
        if any(line.startswith('.') and not re.match(r'\.(?:byte|db|dw|ds)\s', line)
               for line in lines):
            raise ValueError(f'Unsupported assembler directive in {source}: {name}')
        symbols = sorted(set(re.findall(r'\b_\w+\b', text)))
        stem = source.stem + '__' + name
        assembly = destination / (stem + '.asm')
        obj = assembly.with_suffix('.rel')
        assembly.write_text('.module ' + stem.replace('.', '_') + '\n.optsdcc -mstm8\n'
                            + ''.join('.globl ' + symbol + '\n' for symbol in symbols)
                            + '.area ' + area + '\n' + text)
        subprocess.run([assembler, '-plosgff', str(obj), str(assembly)], check=True)
        sizes, exported = object_layout(obj)
        for section in FLASH_AREAS:
            actual_sizes[section] += sizes.get(section, 0)
        if set(actual_definitions) & set(exported):
            raise ValueError('Duplicate split definitions: ' + str(source))
        actual_definitions.update(exported)
        outputs.append(obj)
    if set(actual_definitions) != set(definitions):
        raise ValueError('Split definition mismatch: ' + str(source))
    if any(actual_sizes[area] != areas.get(area, 0) for area in FLASH_AREAS):
        raise ValueError('Split instruction/data size mismatch: ' + str(source))
    return outputs


def build_archive(archive, objects, archiver, assembler):
    archive = archive.resolve()
    objects = [source.resolve() for source in objects]
    with tempfile.TemporaryDirectory(prefix='stm8-archive-', dir=archive.parent) as temporary:
        destination = Path(temporary)
        members = []
        for source in objects:
            module = source.name.removeprefix('stm8l15x_').removesuffix('.c.rel')
            if archive.name == 'stm8l_drivers.lib' and module in SPLIT_MODULES:
                members.extend(split_object(source, destination, assembler))
            else:
                members.append(source)
        if len({member.name for member in members}) != len(members):
            raise ValueError('Duplicate archive member names')
        result = destination / archive.name
        subprocess.run([archiver, '-rcs', str(result), *map(str, members)], check=True)
        result.replace(archive)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--archiver', required=True)
    parser.add_argument('--assembler', required=True)
    parser.add_argument('archive', type=Path)
    parser.add_argument('objects', type=Path, nargs='+')
    args = parser.parse_args()
    build_archive(args.archive, args.objects, args.archiver, args.assembler)


if __name__ == '__main__':
    main()