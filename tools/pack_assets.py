#!/usr/bin/env python3
"""Pack JumpKinglet artwork, solid maps and short WAV effects for native PSP."""
import argparse
import gzip
import json
from pathlib import Path
import struct
import shutil
import subprocess
import sys
import tempfile
import wave
import xml.etree.ElementTree as ET
import zlib

from png_image import decode_png
from convert_xnb_texture import read_color_texture

ROOM_WIDTH, ROOM_HEIGHT = 480, 360
ATLAS_SIZE = 128
WIDE_ATLAS_SIZE = 256
MAX_SPRITES = 64
PAGE_WIDTH = 512
SOUND_SAMPLES = 4096
ANIMATIONS = ("idle", "walk", "charge", "rise", "fall", "recover")
SOUNDS = ("jump", "land")


def image(path, expected_size, xnbcli=None):
    suffix = path.suffix.lower()
    if suffix == ".png":
        return decode_png(path, expected_size)
    if suffix == ".xnb":
        if xnbcli is None:
            width, height, rgba = read_color_texture(path)
            if (width, height) != expected_size:
                raise ValueError(f"{path}: dimensiones XNB distintas de {expected_size}")
            pixels = bytearray(rgba)
            pixels[0::4], pixels[2::4] = pixels[2::4], pixels[0::4]
            return width, height, 4, 0x28, pixels
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            packed, unpacked = root / "packed", root / "unpacked"
            packed.mkdir()
            unpacked.mkdir()
            shutil.copyfile(path, packed / "texture.xnb")
            subprocess.run([xnbcli, "unpack", str(packed), str(unpacked)], check=True)
            return decode_png(unpacked / "texture.png", expected_size)
    if not (suffix == ".tga" or path.name.lower().endswith(".tga.gz")):
        raise ValueError(f"{path}: formato de imagen no reconocido")

    stream = gzip.open if path.suffix == ".gz" else open
    with stream(path, "rb") as source:
        header = source.read(18)
        if len(header) != 18:
            raise ValueError(f"{path}: cabecera TGA incompleta")
        width, height, depth, flags = struct.unpack_from("<HHBB", header, 12)
        if (header[1:3] != b"\x00\x02" or depth not in (24, 32)
                or flags & 0xC0 or (width, height) != expected_size):
            raise ValueError(f"{path}: se requiere TGA RGB(A) sin RLE de tamaño {expected_size}")
        source.seek(header[0], 1)
        stride = depth // 8
        pixels = source.read(width * height * stride)
        if len(pixels) != width * height * stride:
            raise ValueError(f"{path}: imagen TGA truncada")
    return width, height, stride, flags, pixels


def swizzled(texture, y_start, height, width, alpha, full_color=False):
    source_width, source_height, stride, flags, pixels = texture
    bytes_per_pixel = 4 if full_color else 2
    row_bytes = width * bytes_per_pixel
    linear = bytearray(row_bytes * height)
    rows = min(height, source_height - y_start)
    for y in range(rows):
        src_y = y + y_start if flags & 32 else source_height - 1 - (y + y_start)
        for x in range(source_width):
            src_x = source_width - 1 - x if flags & 16 else x
            src = (src_y * source_width + src_x) * stride
            b, g, r = pixels[src:src + 3]
            a = pixels[src + 3] if stride == 4 and flags & 15 else 255
            if full_color:
                struct.pack_into("<BBBB", linear, y * row_bytes + 4 * x, r, g, b, a)
                continue
            if alpha:
                color = r >> 4 | (g >> 4) << 4 | (b >> 4) << 8 | (a >> 4) << 12
            else:
                color = r >> 3 | (g >> 2) << 5 | (b >> 3) << 11
            struct.pack_into("<H", linear, y * row_bytes + 2 * x, color)

    blocks = bytearray()
    for y in range(0, height, 8):
        for x in range(0, row_bytes, 16):
            for row in range(y, y + 8):
                start = row * row_bytes + x
                blocks.extend(linear[start:start + 16])
    return blocks


def collision_rows(path, slopes=False):
    lines = path.read_text(encoding="ascii").splitlines()
    permitted = {".", "#", "/", "\\"} if slopes else {".", "#"}
    if len(lines) != 45 or any(len(row) != 60 or set(row) - permitted for row in lines):
        raise ValueError(f"{path}: colisiones requieren 45 filas de 60 símbolos válidos")
    return [[sum(1 << x for x, tile in enumerate(row) if tile == symbol)
             for row in lines] for symbol in ("#", "/", "\\")]


def sound(path):
    rate = 44100
    with wave.open(str(path), "rb") as wav:
        frames = wav.getnframes()
        channels, width, source_rate = wav.getnchannels(), wav.getsampwidth(), wav.getframerate()
        if channels not in (1, 2) or width != 2 or not 1 <= source_rate <= 192000:
            raise ValueError(f"{path}: se requiere WAV PCM de 16 bits mono o estéreo hasta 192 kHz")
        samples = (frames * rate + source_rate - 1) // source_rate
        if not 1 <= samples <= SOUND_SAMPLES:
            raise ValueError(f"{path}: efecto de 1 a {SOUND_SAMPLES} muestras a 44100 Hz")
        data = wav.readframes(frames)
        if len(data) != frames * channels * 2:
            raise ValueError(f"{path}: audio truncado")

    pcm = struct.unpack(f"<{frames * channels}h", data)
    if channels == 2:
        pcm = [(left + right) // 2 for left, right in zip(pcm[::2], pcm[1::2])]
    output = bytearray(SOUND_SAMPLES * 2)
    for i in range(samples):
        j, weight = divmod(i * source_rate, rate)
        value = (pcm[j] * (rate - weight) + pcm[min(j + 1, frames - 1)] * weight) // rate
        struct.pack_into("<h", output, i * 2, value)
    return output


PHYSICS = dict(walk=512, gravity=108, terminal=3840, hardLanding=3584,
               recovery=12, chargeFrames=36, jumpX=640, chargeX=12,
               jumpY=1024, chargeY=56, rebound=192)


def fixed_text(value, size):
    text = value.upper().strip()
    if not text or len(text) >= size or any(c not in "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .,!?:-" for c in text):
        raise ValueError(f"texto incompatible o de más de {size - 1} caracteres: {value!r}")
    return text.encode("ascii").ljust(size, b"\0")


def extension(metadata, root, rooms, defined):
    supplied = metadata.get("physics", {})
    if supplied.keys() - PHYSICS.keys() or any(type(v) is not int for v in supplied.values()):
        raise ValueError("se requiere un entero por parámetro físico conocido")
    physics = dict(PHYSICS, **supplied)
    w, g, t, h, r, n, x, dx, y, dy, b = physics.values()
    if not (1 <= w <= 8192 and 1 <= g <= 8192 and 1 <= h <= t <= 8192
            and 0 <= r <= 600 and 1 <= n <= 600 and 0 <= x <= 8192
            and 0 <= dx <= 256 and x + dx * n <= 8192 and 1 <= y <= 8192
            and 0 <= dy <= 256 and y + dy * n <= 8192 and 0 <= b <= 256):
        raise ValueError("parámetros físicos fuera de rango")
    data = bytearray(struct.pack("<24s11i", fixed_text(metadata.get("title", "CAMPANA"), 24),
                                 *physics.values()))
    dialogues = {}
    if "dialogues" in metadata:
        path = root / metadata["dialogues"]
        if path.stat().st_size > 65536:
            raise ValueError("diálogos XML superiores a 64 KiB")
        document = ET.parse(path).getroot()
        if document.tag != "dialogues":
            raise ValueError("se requiere la raíz XML dialogues")
        for entry in document:
            key = entry.attrib["id"]
            if entry.tag != "dialogue" or not key or key in dialogues or not 1 <= len(entry) <= 3:
                raise ValueError("diálogo inválido o duplicado")
            if any(line.tag != "line" or len(line) for line in entry):
                raise ValueError("se requieren elementos line sin etiquetas anidadas")
            dialogues[key] = [fixed_text(line.text or "", 28) for line in entry]
    for room in rooms:
        npcs = room.get("npcs", [])
        if len(npcs) > 4:
            raise ValueError("máximo de cuatro NPC por sala")
        data.extend(struct.pack("<I", int("foreground" in room)))
        for npc in npcs:
            x, y, cell = npc["x"], npc["y"], npc["cell"]
            if (any(type(n) is not int for n in (x, y, cell))
                    or not 0 <= x < ROOM_WIDTH or not 0 <= y < ROOM_HEIGHT or cell not in defined):
                raise ValueError("coordenadas o celda de NPC inválidas")
            lines = dialogues[npc["dialogue"]]
            data.extend(struct.pack("<HHBBH", x, y, cell, len(lines), 0))
            data.extend(b"".join(lines).ljust(84, b"\0"))
        data.extend(bytes((4 - len(npcs)) * 92))
    return data


def bgra(texture):
    w, h, stride, flags, pixels = texture
    for row in range(h):
        y = row if flags & 32 else h - 1 - row
        for col in range(w):
            x = col if not flags & 16 else w - 1 - col
            start = (y * w + x) * stride
            rgb = pixels[start:start+3]
            yield (*rgb, pixels[start+3] if stride == 4 and flags & 15 else 255)


def make_atlas(spec, root, xnbcli):
    if isinstance(spec, str):
        return image(root / spec, (ATLAS_SIZE, ATLAS_SIZE), xnbcli)
    if not isinstance(spec, list) or not 1 <= len(spec) <= 16:
        raise ValueError("el atlas requiere una imagen o una lista de hasta 16 celdas")
    packed = bytearray(ATLAS_SIZE * ATLAS_SIZE * 4)
    for cell, filename in enumerate(spec):
        if filename is None:
            continue
        texture = image(root / filename, (32, 32), xnbcli)
        pixels = bytes(channel for pixel in bgra(texture) for channel in pixel)
        for row in range(32):
            start = (((cell // 4) * 32 + row) * ATLAS_SIZE + cell % 4 * 32) * 4
            packed[start:start+128] = pixels[row*128:(row+1)*128]
    return ATLAS_SIZE, ATLAS_SIZE, 4, 0x28, packed


def make_wide_atlas(spec, root, xnbcli):
    size = spec["size"]
    if len(size) != 2 or any(type(n) is not int or not 1 <= n <= 2048 for n in size):
        raise ValueError("dimensiones de hoja inválidas")
    source_width, source_height = size
    texture = image(root / spec["source"], tuple(size), xnbcli)
    sheet = bytes(channel for pixel in bgra(texture) for channel in pixel)
    entries = spec["frames"]
    if not 1 <= len(entries) <= MAX_SPRITES:
        raise ValueError("se requieren de 1 a 64 rectángulos de atlas")
    atlas = bytearray(WIDE_ATLAS_SIZE * WIDE_ATLAS_SIZE * 4)
    descriptors = bytearray()
    # Pack rows offline, ordered by frame height, keeping manifest IDs stable.
    valid = []
    for index, entry in enumerate(entries):
        x, y, w, h = entry["rect"]
        px, py = entry.get("pivot", [w // 2, h])
        if (any(type(n) is not int for n in (x, y, w, h, px, py))
                or not (0 <= x < x + w <= source_width and 0 <= y < y + h <= source_height)
                or w > WIDE_ATLAS_SIZE or h > WIDE_ATLAS_SIZE
                or not (0 <= px <= w and 0 <= py <= h)):
            raise ValueError(f"rectángulo o pivote inválido en fotograma {index}")
        valid.append((x, y, w, h, px, py))
    positions = [None] * len(entries)
    u = v = row_height = 0
    for index in sorted(range(len(valid)), key=lambda i: -valid[i][3]):
        x, y, w, h, px, py = valid[index]
        if u + w > WIDE_ATLAS_SIZE:
            v += row_height
            u = row_height = 0
        if v + h > WIDE_ATLAS_SIZE:
            raise ValueError("los recortes no caben en el atlas PSP de 256 x 256")
        for row in range(h):
            start = ((y + row) * source_width + x) * 4
            dest = ((v + row) * WIDE_ATLAS_SIZE + u) * 4
            atlas[dest:dest + w * 4] = sheet[start:start + w * 4]
        positions[index] = (u, v, w, h, px, py)
        u += w
        row_height = max(row_height, h)
    for rect in positions:
        descriptors.extend(struct.pack("<6H", *rect))
    descriptors.extend(bytes((MAX_SPRITES - len(valid)) * 12))
    return (WIDE_ATLAS_SIZE, WIDE_ATLAS_SIZE, 4, 0x28, atlas), descriptors, len(valid)


def room_scenery(rooms, defined):
    result = bytearray()
    for room in rooms:
        items = room.get("scenery", [])
        if len(items) > 4:
            raise ValueError("máximo de cuatro decoraciones por sala")
        for item in items:
            x, y, first, count, ticks = (item[key] for key in ("x", "y", "first", "count", "ticks"))
            if (any(type(n) is not int for n in (x, y, first, count, ticks))
                    or not (0 <= x < ROOM_WIDTH and 0 <= y < ROOM_HEIGHT
                            and 0 <= first < first + count <= len(defined) and 1 <= ticks <= 65535)):
                raise ValueError("decoración animada inválida")
            result.extend(struct.pack("<5H", x, y, first, count, ticks))
        result.extend(bytes((4 - len(items)) * 10))
    return result


def composite(base_image, middle_image):
    output = bytearray()
    for bg, fg in zip(bgra(base_image), bgra(middle_image)):
        a = fg[3]
        output.extend((bg[i] * (255 - a) + fg[i] * a + 127) // 255 for i in range(3))
        output.append(255)
    return base_image[0], base_image[1], 4, 0x28, output


def pack(manifest, output, xnbcli=None):
    metadata = json.loads(manifest.read_text(encoding="utf-8"))
    root = manifest.parent
    version = metadata.get("version", 1)
    if type(version) is not int or version not in (1, 2, 3):
        raise ValueError("versión de manifiesto sin soporte")
    rooms = metadata["rooms"]
    if not 1 <= len(rooms) <= 64:
        raise ValueError("se requieren de 1 a 64 salas ordenadas de arriba abajo")
    rich = version == 3
    if not rich and (isinstance(metadata["atlas"], dict) or any("scenery" in room for room in rooms)):
        raise ValueError("rectángulos y decoraciones animadas requieren versión 3")
    room_masks = [collision_rows(root / room["collision"], rich) for room in rooms]
    rows, right, left = ([row for matrix in room_masks for row in matrix[layer]]
                         for layer in range(3))
    if rich:
        atlas, descriptors, count = make_wide_atlas(metadata["atlas"], root, xnbcli)
        atlas_width = WIDE_ATLAS_SIZE
    else:
        atlas = make_atlas(metadata["atlas"], root, xnbcli)
        atlas_width, count = ATLAS_SIZE, 16
    defined = range(count)
    x, y = metadata["spawn"]
    if (type(x) is not int or type(y) is not int or not 0 <= x <= ROOM_WIDTH - 16
            or not 0 <= y <= len(rooms) * ROOM_HEIGHT - 24):
        raise ValueError("posición inicial fuera del mapa")
    mask = sum(1 << col for col in range(x // 8, (x + 15) // 8 + 1))
    foot = y + 24
    if any(row & mask for row in rows[y // 8:(foot - 1) // 8 + 1]) or (
            foot % 8 or foot // 8 < len(rows) and not rows[foot // 8] & mask):
        raise ValueError("la posición inicial debe estar despejada y apoyada")

    animation_data = bytearray()
    for name in ANIMATIONS + (("land",) if rich else ()):
        clip = metadata["animations"][name]
        frames, loop = clip["frames"], clip["loop"]
        if not 1 <= len(frames) <= 16 or not isinstance(loop, bool) or (name == "land" and loop):
            raise ValueError(f"animación {name}: se requieren 1 a 16 fotogramas y loop booleano")
        animation_data.extend(struct.pack("<HH", len(frames), loop))
        for cell, ticks in frames:
            if cell not in defined or not 1 <= ticks <= 65535:
                raise ValueError(f"animación {name}: celda o duración inválida")
            animation_data.extend(struct.pack("<HH", cell, ticks))
        animation_data.extend(bytes((16 - len(frames)) * 4))

    if version == 1 and (metadata.keys() & {"physics", "dialogues", "title"} or
                         any(room.keys() & {"midground", "foreground", "npcs"} for room in rooms)):
        raise ValueError("capas, diálogos, títulos y físicas requieren version 2")
    extra = extension(metadata, root, rooms, defined) if version >= 2 else b""
    output = output.resolve()
    temporary = None
    try:
        with tempfile.NamedTemporaryFile(dir=output.parent, delete=False) as stream:
            temporary = Path(stream.name)
            stream.write(struct.pack("<4sIII", (b"LDP1", b"JKP2", b"JKP3")[version - 1],
                                     len(rooms), x, y))
            stream.write(animation_data)
            for name in SOUNDS:
                stream.write(sound(root / metadata["sounds"][name]))
            if rich:
                fall = metadata["sounds"].get("fall")
                stream.write(sound(root / fall) if fall else bytes(SOUND_SAMPLES * 2))
            stream.write(swizzled(atlas, 0, atlas_width, atlas_width, True, rich))
            if rich:
                stream.write(descriptors)
            stream.write(struct.pack(f"<{len(rows)}Q", *rows))
            if rich:
                stream.write(struct.pack(f"<{len(rows) * 2}Q", *right, *left))
            stream.write(extra)
            if rich:
                stream.write(room_scenery(rooms, defined))
            size = ROOM_WIDTH, ROOM_HEIGHT
            for room in rooms:
                background = image(root / room["background"], size, xnbcli)
                if "midground" in room:
                    background = composite(background, image(root / room["midground"], size, xnbcli))
                stream.write(swizzled(background, 0, 256, PAGE_WIDTH, False))
                stream.write(swizzled(background, 256, 128, PAGE_WIDTH, False))
            if version >= 2:
                for room in rooms:
                    if "foreground" not in room:
                        continue
                    foreground = image(root / room["foreground"], size, xnbcli)
                    stream.write(swizzled(foreground, 0, 256, PAGE_WIDTH, True))
                    stream.write(swizzled(foreground, 256, 128, PAGE_WIDTH, True))
        temporary.replace(output)
    finally:
        if temporary is not None:
            temporary.unlink(missing_ok=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--xnbcli", type=Path, help="ejecutable local opcional de xnbcli")
    args = parser.parse_args()
    try:
        pack(args.manifest, args.output, args.xnbcli.resolve() if args.xnbcli else None)
    except (OSError, ValueError, TypeError, KeyError, struct.error, wave.Error, EOFError,
            ET.ParseError, zlib.error, subprocess.CalledProcessError) as error:
        print(f"pack_assets: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
