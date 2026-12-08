#!/usr/bin/env python3
"""Compile private Main Babe dialogue and artwork from a local installation."""

import argparse
from decimal import Decimal
import json
from pathlib import Path
import struct
import xml.etree.ElementTree as ET

from PIL import Image

from import_localization import managed_resource, string_resources
from prepare_parallax19 import swizzle

EXTRA = "¡¿Ááéíñóú“”…ü"
NAMES = ("old_man", "skeleton", "hermit", "merchant")


def localizations(root):
    paths = (root / "en-US", root / "_LANGUAGEFILES/Spanish - Spain/es-ES")
    tables = []
    for path in paths:
        languages = [string_resources(managed_resource((path / dll).read_bytes()))
                     for dll in ("LanguageJK.resources.dll", "JumpKing.resources.dll")]
        tables.append(languages)
    return tables


def font(directory):
    base = directory / "sf_small"
    info = json.loads(base.with_suffix(".json").read_text())
    with Image.open(base.with_suffix(".png")) as image:
        texture = swizzle(image.convert("RGBA"), 128, 128, True)
    source = {g["char"]: g for g in info["glyphs"]}
    codes = "".join(map(chr, range(32, 127))) + EXTRA
    metrics = {}
    for char in codes:
        g = source[char]
        fields = (*g["rect"], *g["crop"][:2], *g["kerning"], info["spacing"])
        if len(fields) != 10 or any(value != int(value) for value in fields):
            raise ValueError("unsupported glyph metrics")
        metrics[char] = tuple(map(int, fields))
    return texture, metrics, {char: i + 32 for i, char in enumerate(codes)}


def wrap(text, width, metrics, encoding):
    def measure(row):
        pen = right = 0
        for index, char in enumerate(row):
            _, _, _, _, _, _, left, body, right, spacing = metrics[char]
            pen += (spacing + left if index else max(0, left)) + body + right
        return pen - min(0, right)

    def words(line):
        row = ""
        for word in line.split(" "):
            if row and measure(row + " " + word) <= width:
                row += " " + word
                continue
            if row:
                yield row
                row = ""
            for char in word:
                if row and measure(row + char) > width:
                    yield row
                    row = ""
                row += char
        yield row

    rows = [row for line in text.splitlines() for row in words(line)]
    value = b"\n".join(bytes(encoding[c] for c in row) for row in rows)
    if not value or len(value) > 160 or len(rows) > 12:
        raise ValueError("dialogue exceeds native page capacity")
    return value + b"\0"


def shoes_overlay(pack, textures):
    with pack.open("rb") as file:
        if file.read(4) != b"JKP3":
            raise ValueError("the footwear atlas needs the private JKP3")
        file.seek(16 + 7 * 68 + 3 * 8192)
        packed = file.read(256 * 256 * 4)
        frames = file.read(64 * 12)
    linear = bytearray(len(packed))
    cursor = 0
    for y in range(0, 256, 8):
        for x in range(0, 1024, 16):
            for row in range(8):
                start = (y+row)*1024+x
                linear[start:start+16] = packed[cursor:cursor+16]
                cursor += 16
    native = Image.frombytes("RGBA", (256,256), bytes(linear))
    with Image.open(textures / "king/base.xnb.png") as image:
        base = image.convert("RGBA")
    with Image.open(textures / "king/shoes.xnb.png") as image:
        shoes = image.convert("RGBA")
    if base.size != (832,384) or shoes.size != base.size:
        raise ValueError("unexpected character or Shoes atlas")
    origin = {}
    for y in range(0, 384-47, 48):
        for x in range(32, 832-47, 48):
            origin.setdefault(base.crop((x,y,x+48,y+48)).tobytes(), []).append((x,y))
    atlas = Image.new("RGBA", (256,64))
    entries = []
    for i in range(16):
        if 9 <= i <= 11:
            entries.append(bytes(12))
            continue
        u,v,w,h,px,py = struct.unpack_from("<6H", frames, (19+i)*12)
        if (w,h,px,py) != (48,48,24,48):
            raise ValueError("unexpected player frame dimensions or anchor")
        matches = origin.get(native.crop((u,v,u+w,v+h)).tobytes(), [])
        if len(matches) != 1:
            raise ValueError(f"player frame {19+i} has no unique base atlas match")
        x,y = matches[0]
        overlay = shoes.crop((x,y,x+w,y+h))
        left,top,right,bottom = overlay.getbbox()
        tile = overlay.crop((left,top,right,bottom))
        if tile.width > 32 or tile.height > 32:
            raise ValueError("shoe overlay exceeds tile")
        u,v = (i%8)*32,(i//8)*32
        atlas.paste(tile,(u,v))
        entries.append(struct.pack("<6H",u,v,tile.width,tile.height,left,top))
    return swizzle(atlas,256,64,True) + b"".join(entries)


def compile_dialogue(content, converted, fonts, pack, unwrapped=False):
    source = content / "props/textures/old_man"
    translations = localizations(content.parent)
    font_texture, metrics, encoding = font(fonts)
    atlas = Image.new("RGBA", (256, 256))
    px = py = row_h = 0
    pool = bytearray()
    quotes, lines, actors, keys = [], [], [], set()

    def add_quote(node, kind, screen, width):
        if node is None:
            return
        start = len(lines)
        for entry in node.findall("lines/string"):
            key = entry.text.strip()
            keys.add(key)
            offsets = []
            for primary, secondary in translations:
                text = primary[key]
                if key not in secondary:
                    raise ValueError(f"missing corroborating key {key}")
                offsets.append(len(pool))
                if unwrapped:
                    value = bytes(encoding[c] for c in " ".join(text.split()))
                    if not value or len(value) > 160:
                        raise ValueError("dialogue exceeds native page capacity")
                    pool.extend(value + b"\0")
                else:
                    pool.extend(wrap(text, width, metrics, encoding))
            lines.append(struct.pack("<2H", *offsets))
        if len(lines) > start:
            quotes.append(struct.pack("<4H", kind, screen, start, len(lines) - start))

    for name in NAMES:
        merchant = name == "merchant"
        xml = f"{'merchant' if merchant else 'lines'}/{name}_quotes.xml"
        root = ET.parse(source / xml).getroot()
        r = root.find("settings") if merchant else root
        x, y, cx, cy = (int(r.findtext(s)) for s in ("position/X", "position/Y", "sprite_cells/X", "sprite_cells/Y"))
        with Image.open(converted / "textures/props/textures/old_man" / f"{name}.xnb.png") as image:
            im = image.convert("RGBA")
        if im.width % cx or im.height % cy or im.width > 256:
            raise ValueError("invalid NPC sprite grid")
        if px + im.width > 256:
            px, py, row_h = 0, py + row_h, 0
        if py + im.height > 256:
            raise ValueError("NPC atlas is full")
        atlas.paste(im, (px, py))
        w, h = im.width // cx, im.height // cy
        bw = int(r.findtext("bubble_format/width"))
        anchor = ((r.findtext("bubble_format/direction") == "Right")
                  | ((r.findtext("bubble_format/anchor/X") == "Right") << 1)
                  | ((r.findtext("bubble_format/anchor/Y") == "Up") << 2))
        first = len(quotes)
        width = bw * 272 // 360
        add_quote(r.find("intro_quote"), 0, 0, width)
        for group in r.findall("flag_quotes/OldManFlagQuote"):
            if group.findtext("flag") != "CompletedNormalGame":
                raise ValueError("unexpected NPC flag")
            for quote in group.findall("quotes/OldManQuote"):
                add_quote(quote, 1, 0, width)
        for group in r.findall("screens/OldManScreen"):
            for quote in group.findall("quotes/OldManQuote"):
                add_quote(quote, 2, int(group.findtext("screen")), width)
        if merchant:
            if (root.findtext("sale_item"), root.findtext("currency_type"),
                root.findtext("price_increase")) != ("Shoes", "GoldRing", "1"):
                raise ValueError("unexpected base-campaign trade")
            for group, kind in (("sale_lines", 3), ("sold_lines", 5), ("no_gold_lines", 6)):
                for quote in root.findall(group + "/OldManQuote"):
                    add_quote(quote, kind, 0, width)
            add_quote(root.find("sell_quote"), 4, 0, width)

        def frames(kind):
            result = []
            elapsed = Decimal(0)
            for f in r.findall(f"{kind}_animation/frames/AnimationFrame"):
                index = int(f.findtext("sprite_index"))
                stop = elapsed + Decimal(f.findtext("duration")) * 60
                ticks = round(stop) - round(elapsed)
                elapsed = stop
                if not 0 <= index < cx * cy or not 1 <= ticks <= 65535:
                    raise ValueError("invalid NPC frame")
                result.append(struct.pack("<3H", px + index % cx * w, py + index // cx * h, ticks))
            if not 1 <= len(result) <= 8:
                raise ValueError("invalid NPC clip count")
            return len(result), b"".join(result).ljust(48, b"\0")

        count, idle = frames("busy")
        talk_count, talk = frames("talk")
        tw, th = (int(r.findtext(f"trigger_box/{k}")) for k in ("width", "height"))
        tx, ty = (round(Decimal(at) - size * Decimal(r.findtext(f"trigger_box/center_{axis}")))
                  for at, size, axis in ((x, tw, "x"), (y, th, "y")))
        delay = round(Decimal(r.findtext("talk_delay", "0")) * 60)
        reveal = max(1, round(Decimal(r.findtext("talking_speed", "0.09")) * 60))
        actors.append(struct.pack("<5H2h10H", int(r.findtext("home_screen")),
                                  x, y, w, h, tx, ty, tw, th, bw, anchor, delay, reveal,
                                  count, talk_count, first, len(quotes) - first) + idle + talk)
        px += im.width
        row_h = max(row_h, im.height)

    raven = ET.parse(source.parent / "raven/raven.ravset").getroot()
    if (raven.findtext("item"), raven.findtext("texture")) != ("GoldRing", "raven"):
        raise ValueError("unexpected Main Babe raven")
    perches = []
    for perch in raven.findall("positions/RavenPosition"):
        fields = [int(perch.findtext(k)) for k in ("screen", "position/X", "position/Y")]
        fields += [("false", "true").index(perch.findtext("treasure"))]
        fields += [("Right", "Left").index(perch.findtext(k)) for k in ("look_direction", "fly_direction")]
        perches.append(struct.pack("<6H", *fields))
    if len(perches) != 14:
        raise ValueError("unexpected raven route count")
    if px + 72 > 256:
        px, py = 0, py + row_h
    if py + 32 > 256:
        raise ValueError("raven art exceeds atlas capacity")
    textures = converted / "textures"
    with Image.open(textures / "props/textures/raven/raven.xnb.png") as image:
        if image.size != (144, 128):
            raise ValueError("unexpected raven spritesheet")
        atlas.paste(image.crop((0, 0, 32, 32)).convert("RGBA"), (px, py))
        atlas.paste(image.crop((0, 32, 32, 64)).convert("RGBA"), (px + 32, py))
    with Image.open(textures / "props/worlditems/gold_ring.xnb.png") as image:
        if image.size != (8, 4):
            raise ValueError("unexpected ring size")
        atlas.paste(image.convert("RGBA"), (px + 64, py))
    locations = []
    for location in ET.parse(content / "gui/location_settings.xml").findall("locations/Location"):
        screen = int(location.findtext("unlock"))
        if not 1 <= screen <= 43:
            continue
        key = location.findtext("name")
        offsets = []
        for primary, _ in translations:
            title = wrap(primary[key], 300, metrics, encoding)
            if b"\n" in title:
                raise ValueError("location title requires multiple rows")
            offsets.append(len(pool))
            pool.extend(title)
        locations.append((screen, *offsets))
    if len(locations) != 10:
        raise ValueError("unexpected Main Babe location count")

    if len(keys) != 319 or len(quotes) > 128 or len(lines) > 384 or len(pool) > 49152:
        raise ValueError("unexpected Main Babe dialogue coverage or capacity")
    return (swizzle(atlas, 256, 256, True) + font_texture +
            struct.pack("<4s4H", b"JD20", len(quotes), len(lines), len(pool), 0) +
            b"".join(actors) + struct.pack("<2H", px, py) + b"".join(perches) +
            b"".join(struct.pack("<3H", *location) for location in sorted(locations)) +
            b"".join(struct.pack("<10h", *g) for g in metrics.values()) +
            b"".join(quotes).ljust(1024, b"\0") + b"".join(lines).ljust(1536, b"\0") +
            pool.ljust(49152, b"\0") + bytes(20) + shoes_overlay(pack, textures)), (len(keys), len(quotes), len(lines))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("content", "converted", "fonts", "pack", "output"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--unwrapped", action="store_true", help="Keep whole pages for the 0.20.1 renderer")
    a = parser.parse_args()
    payload, (keys, quotes, lines) = compile_dialogue(a.content, a.converted, a.fonts, a.pack, a.unwrapped)
    with a.output.open("xb") as file:
        file.write(payload)
    print(f"{keys} keys per language, {quotes} quotes, {lines} dialogue pages, {len(payload)} bytes")


if __name__ == "__main__":
    main()
