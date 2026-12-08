#!/usr/bin/env python3
"""Compile the four Main Babe weather groups and their original masks locally."""

import argparse
from pathlib import Path
import struct
import xml.etree.ElementTree as ET

from PIL import Image
from prepare_parallax19 import swizzle


def rectangles(mask):
    active = {}
    spans = []
    for y in range(361):
        row = mask[y * 480:(y + 1) * 480]
        current = []
        start = None
        for x, pixel in enumerate([*row, None]):
            visible = pixel == (0, 148, 255, 255)
            if visible and start is None:
                start = x
            if not visible and start is not None:
                current.append((start, x))
                start = None
        present = set(current)
        for span in list(active):
            if span not in present:
                spans.append((span[0], active.pop(span), span[1], y))
        for span in current:
            active.setdefault(span, y)
    return spans


def build(content, textures):
    meta = ET.parse(content / "particles/weather.xml")
    groups = ("light_rain", "rain", "light_snow", "snow")
    configs = {e.findtext("name"): e for e in meta.findall("weathers/Weather")}
    effects, atlases, rects = [], [], []
    rooms = [(0, 0, 0, 0)] * 43
    for group, name in enumerate(groups):
        config = configs[name]
        effects.append((int(config.findtext("fps")), int(config.findtext("foreground") == "true")))
        atlas = Image.new("RGBA", (256, 256))
        prefix = "light snow" if name == "light_snow" else name
        for index in range(4):
            with Image.open(textures / "particles" / name / f"{prefix}{index}.xnb.png") as f:
                if f.size != (120, 120):
                    raise ValueError("invalid weather tile dimensions")
                atlas.paste(f.convert("RGBA"), (128 * (index % 2), 128 * (index // 2)))
        atlases.append(swizzle(atlas, 256, 256, True))
        for screen in map(lambda node: int(node.text), config.findall("screens/int")):
            if not 1 <= screen <= 43:
                continue
            if rooms[screen-1][2]:
                raise ValueError("multiple weather layers on one screen")
            mask = textures / "screens/masks" / f"{name}mask{screen}.xnb.png"
            spans = [(0, 0, 480, 360)]
            if mask.is_file():
                with Image.open(mask) as image:
                    if image.size == (480, 360):
                        spans = rectangles(list(image.convert("RGBA").getdata()))
                    elif image.size != (1, 1):
                        raise ValueError("unexpected weather mask dimensions")
            sprites = sum(((x1-1)//120-x0//120+1)*((y1-1)//120-y0//120+1)
                          for x0, y0, x1, y1 in spans)
            if not spans or sprites > 384:
                raise ValueError("weather mask exceeds native bounds")
            rooms[screen-1] = (group, len(rects), len(spans), sprites)
            rects.extend(spans)
    if len(rects) > 192:
        raise ValueError("weather mask table exceeds native bounds")
    return (b"".join(atlases) + struct.pack("<4s2H", b"JW20", len(rects), 0) +
            b"".join(struct.pack("<2H", *e) for e in effects) +
            b"".join(struct.pack("<4H", *r) for r in rooms) +
            b"".join(struct.pack("<4H", *r) for r in rects).ljust(192 * 8, b"\0")), rooms


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("content", "converted", "output"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    payload, rooms = build(args.content, args.converted / "textures")
    with args.output.open("xb") as file:
        file.write(payload)
    print(sum(room[2] != 0 for room in rooms), "weather screens, max", max(room[3] for room in rooms),
          "sprites per layer,", len(payload), "bytes")


if __name__ == "__main__":
    main()
