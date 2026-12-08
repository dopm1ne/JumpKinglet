#!/usr/bin/env python3
"""Compile four private SpriteFont exports for the PSP text renderer."""

import argparse
import json
from pathlib import Path
import struct

from PIL import Image
from prepare_parallax19 import swizzle

FONTS = ("sf_litter_lover2_bold", "sf_small", "sf_pixolde_bold", "sf_pixolde")
CHARS = "".join(map(chr, range(32, 127))) + "ÁÉÍÓÚÜÑáéíóúüñ¡¿“”…ÖÄöäÅå"


def build(directory):
    textures, metrics = [], []
    for i, name in enumerate(FONTS):
        height = 256 if i == 0 else 128
        source = directory / name
        info = json.loads(source.with_suffix(".json").read_text())
        with Image.open(source.with_suffix(".png")) as im:
            if im.size != (info["width"], info["height"]) or im.width > 128 or im.height > height:
                raise ValueError("unexpected font texture size")
            textures.append(swizzle(im.convert("RGBA"), 128, height, True))
        glyphs = {g["char"]: g for g in info["glyphs"]}
        for char in CHARS:
            g = glyphs[char]
            values = (*g["rect"], *g["crop"][:2], *g["kerning"], info["spacing"])
            if any(int(x) != x for x in values):
                raise ValueError("fractional sprite font metrics")
            metrics.append(struct.pack("<10h", *map(int, values)))
    return b"".join(textures) + b"JU21" + b"".join(metrics)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fonts", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    with args.output.open("xb") as out:
        out.write(build(args.fonts))


if __name__ == "__main__":
    main()
