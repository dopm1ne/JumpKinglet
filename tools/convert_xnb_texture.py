#!/usr/bin/env python3
"""Convert an owned or licensed RGBA8 XNB texture to PNG or JumpKinglet-compatible TGA."""
import argparse
import os
from pathlib import Path
import struct
import sys
import tempfile
import zlib

from inventory_assets import xnb_header, xnb_root_layout

COLOR = 0
TEXTURE_READER = "Microsoft.Xna.Framework.Content.Texture2DReader"
MAX_DIMENSION = 8192


def read_color_texture(path):
    with path.open("rb") as stream:
        length = os.fstat(stream.fileno()).st_size
        prefix = stream.read(4096)
        header = xnb_header(prefix, length)
        if header["status"] != "header_verified":
            raise ValueError(f"encabezado XNB no válido: {header['status']}")
        if header["compression"] != "none":
            raise ValueError(f"compresión XNB sin soporte: {header['compression']}")
        if header["platform"] != "w" or header["version"] != 5:
            raise ValueError("plataforma o versión XNB sin soporte (se requiere XNBw 5)")
        reader, shared, offset = xnb_root_layout(prefix)
        if reader != TEXTURE_READER or shared:
            raise ValueError("se requiere Texture2DReader sin recursos compartidos")
        stream.seek(offset)
        pixel_format, width, height, mipmaps = struct.unpack("<4I", stream.read(16))
        if pixel_format != COLOR:
            raise ValueError(f"formato de textura sin soporte: {pixel_format}")
        if not (1 <= width <= MAX_DIMENSION and 1 <= height <= MAX_DIMENSION):
            raise ValueError("dimensiones de textura fuera de rango")
        if not 1 <= mipmaps <= max(width, height).bit_length():
            raise ValueError("cantidad de mipmaps no válida")

        pixels = b""
        for level in range(mipmaps):
            size = struct.unpack("<I", stream.read(4))[0]
            expected = max(1, width >> level) * max(1, height >> level) * 4
            if size != expected or size > length - stream.tell():
                raise ValueError(f"tamaño de mipmap no válido: nivel {level}")
            if level == 0:
                pixels = stream.read(size)
                if len(pixels) != size:
                    raise ValueError("mipmap base truncado")
            else:
                stream.seek(size, os.SEEK_CUR)
        if stream.tell() != length:
            raise ValueError("datos extra después de los mipmaps")
    return width, height, pixels


def png_chunk(name, data):
    return struct.pack(">I", len(data)) + name + data + struct.pack(">I", zlib.crc32(name + data))


def write_png(stream, width, height, pixels):
    stream.write(b"\x89PNG\r\n\x1a\n")
    stream.write(png_chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)))
    compress = zlib.compressobj()
    stride = width * 4
    for offset in range(0, len(pixels), stride):
        compressed = compress.compress(b"\0" + pixels[offset:offset + stride])
        if compressed:
            stream.write(png_chunk(b"IDAT", compressed))
    stream.write(png_chunk(b"IDAT", compress.flush()))
    stream.write(png_chunk(b"IEND", b""))


def write_tga(stream, width, height, pixels):
    stream.write(struct.pack("<BBBHHBHHHHBB", 0, 0, 2, 0, 0, 0, 0, 0,
                             width, height, 32, 0x28))
    stride = width * 4
    for offset in range(0, len(pixels), stride):
        row = bytearray(pixels[offset:offset + stride])
        row[0::4], row[2::4] = row[2::4], row[0::4]
        stream.write(row)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    encoder = {".png": write_png, ".tga": write_tga}.get(args.output.suffix.lower())
    if not encoder or args.source.resolve() == args.output.resolve():
        parser.error("se requiere una salida distinta en formato .png o .tga")

    temporary = None
    try:
        texture = read_color_texture(args.source)
        with tempfile.NamedTemporaryFile(dir=args.output.parent, delete=False) as stream:
            temporary = Path(stream.name)
            encoder(stream, *texture)
        temporary.replace(args.output)
    except (OSError, ValueError, IndexError, struct.error) as error:
        print(f"convert_xnb_texture: {error}", file=sys.stderr)
        return 1
    finally:
        if temporary is not None:
            temporary.unlink(missing_ok=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
