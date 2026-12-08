#!/usr/bin/env python3
"""Build an external CC0 campaign with a dialogue and foreground, optionally 64 rooms."""
import argparse
import json
from pathlib import Path
import struct
import tempfile

from convert_xnb_texture import write_png
from pack_assets import bgra, image, pack


def fixture(output, stress, xnbcli=None):
    source = Path(__file__).resolve().parents[1] / "assets/jumpkinglet"
    data = json.loads((source / "manifest.json").read_text())
    data.update(version=2, title="TORRE CC0", dialogues="dialogues.xml")
    data["atlas"] = str(source / data["atlas"])
    data["sounds"] = {name: str(source / filename) for name, filename in data["sounds"].items()}
    for room in data["rooms"]:
        for key in ("background", "collision"):
            room[key] = str(source / room[key])

    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        if xnbcli is not None:
            atlas = image(Path(data["atlas"]), (128, 128))
            atlas_bytes = bytes(channel for b, g, r, a in bgra(atlas)
                                for channel in (r * a // 255, g * a // 255, b * a // 255, a))
            reader = b"Microsoft.Xna.Framework.Content.Texture2DReader, Microsoft.Xna.Framework.Graphics"
            payload = (bytes((1, len(reader))) + reader + struct.pack("<I", 0) + b"\0\1"
                       + struct.pack("<5I", 0, 128, 128, 1, len(atlas_bytes)) + atlas_bytes)
            (root / "atlas.xnb").write_bytes(b"XNBw\x05\0" + struct.pack("<I", len(payload) + 10) + payload)
            data["atlas"] = "atlas.xnb"
        first = image(Path(data["rooms"][0]["background"]), (480, 360))
        pixels = bytes(channel for b, g, r, a in bgra(first) for channel in (r, g, b, a))
        with (root / "background.png").open("wb") as stream:
            write_png(stream, 480, 360, pixels)
        data["rooms"][0]["background"] = "background.png"

        # Sparse authored overlay. It leaves traversable platforms visible.
        front = bytearray(480 * 360 * 4)
        for y in range(60):
            for x in range(16):
                offset = (y * 480 + x) * 4
                front[offset:offset + 4] = bytes((116, 142, 118, 100 + y % 20))
        with (root / "front.png").open("wb") as stream:
            write_png(stream, 480, 360, front)
        data["rooms"][2].update(foreground="front.png",
                                npcs=[{"x": 108, "y": 344, "cell": 2, "dialogue": "guide"}])
        (root / "dialogues.xml").write_text(
            '<dialogues><dialogue id="guide"><line>BIENVENIDO A LA TORRE.</line>'
            '<line>MANTEN X Y SUELTA.</line></dialogue></dialogues>', encoding="utf-8")
        if stress:
            data["title"] = "ESTRES CC0"
            data["rooms"] = (data["rooms"] * 22)[:64]
        manifest = root / "manifest.json"
        manifest.write_text(json.dumps(data), encoding="utf-8")
        pack(manifest, output, xnbcli)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--stress", action="store_true")
    parser.add_argument("--xnbcli", type=Path)
    args = parser.parse_args()
    fixture(args.output, args.stress, args.xnbcli.resolve(strict=True) if args.xnbcli else None)
