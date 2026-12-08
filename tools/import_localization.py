#!/usr/bin/env python3
"""Export string resources from a local Jump King satellite DLL to private JSON."""

import argparse
import json
from pathlib import Path
import struct


def region(data, offset, size):
    if offset < 0 or size < 0 or offset + size > len(data):
        raise ValueError("truncated data or invalid offset")
    return data[offset:offset + size]


def u16(data, offset):
    return struct.unpack("<H", region(data, offset, 2))[0]


def u32(data, offset):
    return struct.unpack("<I", region(data, offset, 4))[0]


def managed_resource(image):
    """Read the single length-prefixed resource in these CLI satellite assemblies."""
    pe = u32(image, 0x3C)
    if image[:2] != b"MZ" or region(image, pe, 4) != b"PE\0\0":
        raise ValueError("invalid PE signature")
    sections = u16(image, pe + 6)
    optional_size = u16(image, pe + 20)
    optional = region(image, pe + 24, optional_size)
    magic = u16(optional, 0)
    directories = {0x10B: 96, 0x20B: 112}.get(magic)
    if directories is None or u32(optional, directories - 4) <= 14:
        raise ValueError("missing CLI header")

    def from_rva(rva, size):
        if not rva or not size:
            raise ValueError("empty CLI directory")
        table = pe + 24 + optional_size
        for index in range(sections):
            section = region(image, table + 40 * index, 40)
            address, raw_size, raw_offset = struct.unpack_from("<III", section, 12)
            delta = rva - address
            if 0 <= delta and delta + size <= raw_size:
                return region(image, raw_offset + delta, size)
        raise ValueError("CLI directory outside file-backed sections")

    cli = from_rva(u32(optional, directories + 14 * 8), 0x48)
    if u32(cli, 0) < 0x48:
        raise ValueError("invalid CLI header")
    resources = from_rva(u32(cli, 24), u32(cli, 28))
    size = u32(resources, 0)
    if size != len(resources) - 4:
        raise ValueError("expected a single embedded resource")
    return resources[4:]


def read_varuint(data, offset):
    value = 0
    for shift in range(0, 35, 7):
        byte = region(data, offset, 1)[0]
        offset += 1
        if shift == 28 and byte > 7:
            break
        value |= (byte & 127) << shift
        if byte < 128:
            return value, offset
    raise ValueError("invalid length or resource type")


def read_string(data, offset, encoding):
    length, offset = read_varuint(data, offset)
    return region(data, offset, length).decode(encoding), offset + length


def string_resources(data):
    if u32(data, 0) != 0xBEEFCACE or u32(data, 4) != 1:
        raise ValueError("unsupported resource manager header")
    offset = 12 + u32(data, 8)
    if u32(data, offset) != 2:
        raise ValueError("expected .resources version 2")
    count = u32(data, offset + 4)
    if u32(data, offset + 8) != 0:
        raise ValueError("expected a resource table without user-defined types")
    hashes = (offset + 12 + 7) & ~7
    positions = hashes + 4 * count
    names_start = positions + 4 * count + 4
    values_start = u32(data, names_start - 4)
    names = region(data, names_start, values_start - names_start)
    values = data[values_start:]
    records = []
    keys = set()
    for i in range(count):
        key, end = read_string(names, u32(data, positions + 4 * i), "utf-16le")
        if key in keys:
            raise ValueError("duplicate resource key")
        keys.add(key)
        records.append((u32(names, end), key))
    records.sort()
    strings = {}
    for i, (start, key) in enumerate(records):
        end = records[i + 1][0] if i + 1 < count else len(values)
        record = region(values, start, end - start)
        code, start = read_varuint(record, 0)
        if code != 1:
            continue
        value, end = read_string(record, start, "utf-8")
        if end != len(record):
            raise ValueError("invalid trailing string data")
        strings[key] = value
    return strings


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("satellite", type=Path)
    parser.add_argument("output", type=Path, help="new JSON file outside public source")
    args = parser.parse_args()
    try:
        strings = string_resources(managed_resource(args.satellite.read_bytes()))
        with args.output.open("x", encoding="utf-8") as out:
            json.dump(strings, out, ensure_ascii=False, indent=2, sort_keys=True)
            out.write("\n")
    except (OSError, ValueError) as error:
        parser.error(str(error))
    print(f"{len(strings)} strings exported")


if __name__ == "__main__":
    main()
