import struct
import subprocess
from pathlib import Path
import sys
import tempfile
import zlib


def xnb(reader, payload, flags=0):
    name = reader.encode()
    data = bytes((1, len(name))) + name + struct.pack("<I", 0) + b"\0\1" + payload
    return b"XNBw" + bytes((5, flags)) + struct.pack("<I", len(data) + 10) + data


with tempfile.TemporaryDirectory() as directory:
    root = Path(directory)
    source = root / "synthetic.xnb"
    png = root / "synthetic.png"
    tga = root / "synthetic.tga"
    reader = "Microsoft.Xna.Framework.Content.Texture2DReader"
    rgba = bytes((175, 65, 30, 255, 0, 40, 70, 128, 77, 88, 99, 0, 80, 60, 40, 17))
    mip = b"\x12\x34\x56\x78"
    payload = struct.pack("<5I", 0, 2, 2, 2, 16) + rgba + struct.pack("<I", 4) + mip
    source.write_bytes(xnb(reader, payload))
    command = [sys.executable, sys.argv[1], str(source)]
    subprocess.run(command + [str(png)], check=True)
    subprocess.run(command + [str(tga)], check=True)

    output = png.read_bytes()
    assert output[:8] == b"\x89PNG\r\n\x1a\n"
    offset = 8
    chunks = {}
    while offset < len(output):
        size, kind = struct.unpack_from(">I4s", output, offset)
        data = output[offset + 8:offset + 8 + size]
        crc = struct.unpack_from(">I", output, offset + 8 + size)[0]
        assert zlib.crc32(kind + data) == crc
        chunks.setdefault(kind, bytearray()).extend(data)
        offset += size + 12
    assert struct.unpack(">IIBBBBB", chunks[b"IHDR"])[:4] == (2, 2, 8, 6)
    assert zlib.decompress(chunks[b"IDAT"]) == b"\0" + rgba[:8] + b"\0" + rgba[8:]
    tga_data = tga.read_bytes()
    assert struct.unpack_from("<HHBB", tga_data, 12) == (2, 2, 32, 40)
    assert tga_data[18:] == bytes(channel for i in range(0, len(rgba), 4)
                                 for channel in (rgba[i+2], rgba[i+1], rgba[i], rgba[i+3]))

    for invalid, message in (
        (xnb(reader, payload, 0x40), "lz4"),
        (xnb(reader, payload, 0x80), "lzx"),
        (xnb(reader, payload[:-1]), "mipmap"),
        (xnb(reader, b"\x01" + payload[1:]), "formato de textura"),
        (xnb("Synthetic.Texture2DReader", payload), "Texture2DReader"),
    ):
        source.write_bytes(invalid)
        result = subprocess.run(command + [str(png)], capture_output=True, text=True)
        assert result.returncode != 0 and message in result.stderr
        assert png.read_bytes() == output
