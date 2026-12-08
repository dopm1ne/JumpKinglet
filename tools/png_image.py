"""Read the non-interlaced PNG formats used by the offline asset packer."""
import struct
import zlib


def paeth(a, b, c):
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    return a if pa <= pb and pa <= pc else b if pb <= pc else c


def decode_png(path, expected):
    data = path.read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError(f"{path}: firma PNG inválida")
    offset, palette, transparency, compressed = 8, b"", b"", bytearray()
    width = 0
    while offset + 12 <= len(data):
        length, kind = struct.unpack_from(">I4s", data, offset)
        end = offset + 8 + length
        if end + 4 > len(data):
            raise ValueError(f"{path}: bloque PNG truncado")
        body = data[offset + 8:end]
        if zlib.crc32(kind + body) != struct.unpack_from(">I", data, end)[0]:
            raise ValueError(f"{path}: CRC PNG inválido")
        offset = end + 4
        if kind == b"IHDR":
            if width or offset != 33:
                raise ValueError(f"{path}: cabecera PNG inválida")
            width, height, depth, color, cm, fm, interlace = struct.unpack(">IIBBBBB", body)
            if ((width, height) != expected or cm or fm or interlace
                    or color not in (2, 3, 6) or depth not in ((1, 2, 4, 8) if color == 3 else (8,))):
                raise ValueError(f"{path}: se requiere PNG RGB/RGBA8 o indexado no entrelazado {expected}")
        elif kind == b"PLTE":
            palette = body
        elif kind == b"tRNS":
            transparency = body
        elif kind == b"IDAT":
            compressed.extend(body)
        elif kind == b"IEND":
            if length or offset != len(data):
                raise ValueError(f"{path}: fin PNG inválido")
            break
        elif kind[0] & 32 == 0:
            raise ValueError(f"{path}: bloque PNG crítico desconocido")
    else:
        raise ValueError(f"{path}: falta IEND")
    if not width or not compressed:
        raise ValueError(f"{path}: no contiene una imagen PNG")
    if color == 3 and (not palette or len(palette) % 3 or len(palette) > 3 * (1 << depth)
                       or len(transparency) > len(palette) // 3):
        raise ValueError(f"{path}: paleta PNG inválida")
    if transparency and color != 3 and (color != 2 or len(transparency) != 6):
        raise ValueError(f"{path}: transparencia PNG inválida")
    transparent_rgb = struct.unpack(">3H", transparency) if transparency and color == 2 else None

    channels = {2: 3, 3: 1, 6: 4}[color]
    row_bytes = (width * channels * depth + 7) // 8
    expected_bytes = height * (row_bytes + 1)
    decoder = zlib.decompressobj()
    raw = decoder.decompress(compressed, expected_bytes + 1)
    if len(raw) != expected_bytes or not decoder.eof or decoder.unused_data:
        raise ValueError(f"{path}: tamaño PNG descomprimido inválido")

    previous = bytearray(row_bytes)
    pixels = bytearray()
    for row in range(height):
        start = row * (row_bytes + 1)
        mode = raw[start]
        line = bytearray(raw[start + 1:start + 1 + row_bytes])
        if mode > 4:
            raise ValueError(f"{path}: filtro PNG inválido")
        if mode:
            for i in range(row_bytes):
                a = line[i - channels] if i >= channels else 0
                b = previous[i]
                c = previous[i - channels] if i >= channels else 0
                prediction = (a, b, (a + b) // 2)[mode - 1] if mode < 4 else paeth(a, b, c)
                line[i] = (line[i] + prediction) & 255
        previous = line
        if color == 3:
            mask = (1 << depth) - 1
            for x in range(width):
                shift = 8 - depth - (x * depth) % 8
                index = (line[x * depth // 8] >> shift) & mask
                if index * 3 + 2 >= len(palette):
                    raise ValueError(f"{path}: color PNG fuera de paleta")
                r, g, b = palette[index * 3:index * 3 + 3]
                a = transparency[index] if index < len(transparency) else 255
                pixels.extend((b, g, r, a))
        else:
            for i in range(0, row_bytes, channels):
                r, g, b = line[i:i + 3]
                a = line[i + 3] if channels == 4 else (0 if (r, g, b) == transparent_rgb else 255)
                pixels.extend((b, g, r, a))
    return width, height, 4, 0x28, pixels
