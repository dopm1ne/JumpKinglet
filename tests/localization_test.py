"""Synthetic PE32/PE32+ satellite fixtures for the offline importer."""

import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile


def string(value, encoding="utf-8"):
    data = value.encode(encoding)
    assert len(data) < 128
    return bytes([len(data)]) + data


def resource():
    data = struct.pack("<6I", 0xBEEFCACE, 1, 0, 2, 2, 0)
    names = string("B", "utf-16le") + struct.pack("<I", 0)
    second = string("A", "utf-16le") + struct.pack("<I", 2)
    return (data + struct.pack("<5I", 0, 0, len(names), 0,
                               len(data) + 20 + len(names) + len(second)) +
            names + second + b"\x02\x01\x01" + string("¡Hola!"))


def satellite(plus):
    data = resource()
    image = bytearray(0x400)
    image[:2] = b"MZ"
    struct.pack_into("<I", image, 0x3C, 0x80)
    image[0x80:0x84] = b"PE\0\0"
    optional = 0x98
    directories = 112 if plus else 96
    size = directories + 16 * 8
    struct.pack_into("<H", image, 0x86, 1)
    struct.pack_into("<H", image, 0x94, size)
    struct.pack_into("<H", image, optional, 0x20B if plus else 0x10B)
    struct.pack_into("<I", image, optional + directories - 4, 16)
    struct.pack_into("<II", image, optional + directories + 14 * 8, 0x2000, 0x48)
    struct.pack_into("<III", image, optional + size + 12, 0x2000, 0x200, 0x200)
    struct.pack_into("<I", image, 0x200, 0x48)
    struct.pack_into("<III", image, 0x218, 0x2080, len(data) + 4, 0)
    struct.pack_into("<I", image, 0x280, len(data))
    image[0x284:0x284 + len(data)] = data
    return image


with tempfile.TemporaryDirectory() as tmp:
    dll = Path(tmp) / "fixture.dll"
    for plus in (False, True):
        image = satellite(plus)
        dll.write_bytes(image)
        output = Path(tmp) / f"{plus}.json"
        command = [sys.executable, sys.argv[1], dll, output]
        subprocess.run(command, check=True)
        assert json.loads(output.read_text(encoding="utf-8")) == {"A": "¡Hola!"}
        assert subprocess.run(command, capture_output=True).returncode != 0
        assert json.loads(output.read_text(encoding="utf-8")) == {"A": "¡Hola!"}
        dll.write_bytes(image[:0x290])
        missing = Path(tmp) / "truncated.json"
        assert subprocess.run(command[:-1] + [missing], capture_output=True).returncode != 0
        assert not missing.exists()
