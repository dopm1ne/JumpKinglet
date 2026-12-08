#!/usr/bin/env python3
"""Build the authorized three-room JumpKinglet 0.7 campaign offline."""
import argparse
import json
from pathlib import Path
import struct
import tempfile
import wave

from convert_xnb_texture import write_png
from pack_assets import bgra, image, pack


def campaign(output):
    source = Path(__file__).resolve().parents[1] / "assets/jumpkinglet"
    document = json.loads((source / "manifest.json").read_text(encoding="utf-8"))
    document.update(version=3, title="TORRE DE LA LUNA", dialogues="story.xml")
    document["animations"]["land"] = {"frames": [[15, 4], [12, 4]], "loop": False}

    with tempfile.TemporaryDirectory() as directory:
        work = Path(directory)
        atlas = list(bgra(image(source / document["atlas"], (128, 128))))
        sheet_width, sheet_height = 832, 384
        sheet = bytearray(sheet_width * sheet_height * 4)

        def pixel(x, y, rgba):
            pos = (y * sheet_width + x) * 4
            sheet[pos:pos+4] = bytes(rgba)

        frames = []
        # Relayout the existing CC0 poses on the larger sheet. No image is scaled.
        for cell in range(16):
            x, y = 400 + cell % 8 * 45, 224 + cell // 8 * 42
            frames.append({"rect": [x, y, 32, 32], "pivot": [16, 32]})
            for dy in range(32):
                for dx in range(32):
                    b, g, r, a = atlas[(cell // 4 * 32 + dy) * 128 + cell % 4 * 32 + dx]
                    pixel(x + dx, y + dy, (r, g, b, a))
        for frame in range(3):
            x, y = 784 + frame * 12, 316
            frames.append({"rect": [x, y, 10, 18], "pivot": [5, 18]})
            for dy in range(18):
                for dx in range(10):
                    dx0 = abs(dx - 5)
                    if dy > 11 and dx0 < 2:
                        pixel(x + dx, y + dy, (117, 81, 61, 255))
                    elif 3 <= dy <= 11 and dx0 < (dy - 1) // 3:
                        pixel(x + dx, y + dy,
                              (236, 105 + frame * 24, 38 if dx0 else 128, 255))
            pixel(x + 4 + frame, y + frame, (235, 181, 86, 177))
        with (work / "torre.png").open("wb") as stream:
            write_png(stream, sheet_width, sheet_height, sheet)
        document["atlas"] = {"source": "torre.png", "size": [sheet_width, sheet_height],
                             "frames": frames}

        for name, filename in document["sounds"].items():
            document["sounds"][name] = str(source / filename)
        with wave.open(document["sounds"]["jump"], "rb") as stream:
            assert (stream.getnchannels(), stream.getsampwidth(), stream.getframerate()) == (1, 2, 44100)
            count = stream.getnframes()
            jump = struct.unpack(f"<{count}h", stream.readframes(count))
        # A quieter descending cue derived offline from the CC0 effect.
        drop = [jump[i // 2] * (len(jump) - i) // (len(jump) * 5) for i in range(len(jump))]
        with wave.open(str(work / "caida.wav"), "wb") as out:
            out.setparams((1, 2, 44100, 0, "NONE", "not compressed"))
            out.writeframes(struct.pack(f"<{len(drop)}h", *drop))
        document["sounds"]["fall"] = "caida.wav"
        (work / "story.xml").write_text(
            '<dialogues><dialogue id="guia"><line>LA LUNA MARCA LA CIMA.</line>'
            '<line>CRUZA LA RAMPA Y SALTA.</line></dialogue></dialogues>', encoding="utf-8")

        for index, room in enumerate(document["rooms"]):
            room["scenery"] = [{"x": 39, "y": 131 - 13 * index,
                                "first": 16, "count": 3, "ticks": 7}]
            for key in ("background", "collision"):
                room[key] = str(source / room[key])
        hall = document["rooms"][2]
        hall["npcs"] = [{"x": 102, "y": 344, "cell": 2, "dialogue": "guia"}]
        rows = [list(line) for line in Path(hall["collision"]).read_text().splitlines()]
        rows[42][14:16] = ["/", "\\"]
        (work / "entrada.txt").write_text("".join("".join(row) + "\n" for row in rows))
        hall["collision"] = "entrada.txt"

        base = image(Path(hall["background"]), (480, 360))
        pixels = bytearray(channel for b, g, r, a in bgra(base) for channel in (r, g, b, a))
        for dx in range(16):
            top = 344 - min(dx, 16 - dx)
            for y in range(top, 344):
                offset = (y * 480 + 112 + dx) * 4
                pixels[offset:offset+4] = bytes((193, 160, 101, 255) if y == top else (95, 84, 78, 255))
        with (work / "entrada.png").open("wb") as stream:
            write_png(stream, 480, 360, pixels)
        hall["background"] = "entrada.png"
        middle = bytearray(480 * 360 * 4)
        for y in range(78, 146):
            for x in range(50, 59):
                if x in (50, 58) or y % 11 in (0, 1):
                    offset = (y * 480 + x) * 4
                    middle[offset:offset+4] = bytes((105, 87, 104, 93))
        with (work / "mamposteria.png").open("wb") as stream:
            write_png(stream, 480, 360, middle)
        hall["midground"] = "mamposteria.png"
        front = bytearray(480 * 360 * 4)
        # A thin foreground chain at the far edge leaves the route unobstructed.
        for y in range(72):
            x = 445 + (y // 4) % 2
            offset = (y * 480 + x) * 4
            front[offset:offset+4] = bytes((132, 113, 99, 180))
        with (work / "cadena.png").open("wb") as stream:
            write_png(stream, 480, 360, front)
        hall["foreground"] = "cadena.png"

        manifest = work / "manifest.json"
        manifest.write_text(json.dumps(document), encoding="utf-8")
        pack(manifest, output)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    campaign(parser.parse_args().output)
