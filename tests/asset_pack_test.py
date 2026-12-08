"""Exercise the real packer and C++ loader with temporary test-only patterns."""
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import wave
import zlib
import os


def tga(path, width, height, rows, flags):
    header = struct.pack("<BBBHHBHHHHBB", 0, 0, 2, 0, 0, 0, 0, 0, width, height,
                         8 * len(rows[0]), flags)
    path.write_bytes(header + b"".join(pixel * width for pixel in rows))


packer, executable, converter = sys.argv[1:]
with tempfile.TemporaryDirectory() as path:
    root = Path(path)
    reader = b"Microsoft.Xna.Framework.Content.Texture2DReader"
    rgba = bytearray(b"\x00\x00\xff\x88" * (128 * 128))
    rgba[8 * 4:9 * 4] = b"\xff\x00\x00\xff"
    payload = (bytes((1, len(reader))) + reader + struct.pack("<I", 0) + b"\0\1"
               + struct.pack("<5I", 0, 128, 128, 1, len(rgba)) + rgba)
    source = root / "atlas.xnb"
    source.write_bytes(b"XNBw\x05\0" + struct.pack("<I", len(payload) + 10) + payload)
    subprocess.run([sys.executable, converter, str(source), str(root / "atlas.tga")], check=True)
    colors = [b"\x00\x00\xff", b"\x00\xff\x00", b"\xff\x00\x00"]
    for i, color in enumerate(colors):
        rows = [color] * 256 + [colors[(i + 1) % 3]] * 104
        tga(root / f"room{i}.tga", 480, 360, rows if i != 1 else rows[::-1],
            32 if i != 1 else 0)
    empty = "." * 60 + "\n"
    (root / "empty.txt").write_text(empty * 45)
    (root / "floor.txt").write_text(empty * 43 + ("#" * 60 + "\n") * 2)
    with wave.open(str(root / "jump.wav"), "wb") as wav:
        wav.setparams((1, 2, 44100, 0, "NONE", "not compressed"))
        wav.writeframes(struct.pack("<h", 1234))
    with wave.open(str(root / "land.wav"), "wb") as wav:
        wav.setparams((2, 2, 22050, 0, "NONE", "not compressed"))
        wav.writeframes(struct.pack("<4h", -2320, -2370, -1330, -1360))
    manifest = {
        "spawn": [80, 1040],
        "atlas": "atlas.tga",
        "animations": {
            name: {"frames": [[12, 5], [15, 7]], "loop": name in ("idle", "walk")}
            for name in ("idle", "walk", "charge", "rise", "fall", "recover")
        },
        "sounds": {"jump": "jump.wav", "land": "land.wav"},
        "rooms": [{"background": f"room{i}.tga",
                   "collision": "floor.txt" if i == 2 else "empty.txt"} for i in range(3)],
    }
    manifest_file = root / "manifest.json"
    output = root / "ledge.pack"
    command = [sys.executable, packer, str(manifest_file), str(output)]
    manifest_file.write_text(json.dumps(manifest))
    subprocess.run(command, check=True)
    baseline = output.read_bytes()

    # An error in the last background must preserve the previously valid output.
    (root / "room2.tga").write_bytes(b"")
    result = subprocess.run(command, capture_output=True, text=True)
    if result.returncode == 0 or output.read_bytes() != baseline:
        raise RuntimeError("packing failure replaced the valid output")
    tga(root / "room2.tga", 480, 360, [colors[2]] * 360, 32)

    def png(path, width, height, depth, color, rows, extras=()):
        def chunk(tag, value):
            return struct.pack(">I", len(value)) + tag + value + struct.pack(">I", zlib.crc32(tag + value))
        data = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, depth,
                                                                 color, 0, 0, 0))
        for tag, value in extras:
            data += chunk(tag, value)
        path.write_bytes(data + chunk(b"IDAT", zlib.compress(b"".join(rows))) + chunk(b"IEND", b""))

    png(root / "grass.png", 480, 360, 8, 6, [b"\0" + b"\0\xff\0\x80" * 480] * 360)
    png(root / "cell.png", 32, 32, 1, 3, [b"\0" + b"\xff" * 4] * 32,
        [(b"PLTE", b"\0\0\0\xff\0\0"), (b"tRNS", b"\0\xff")])
    (root / "dialogues.xml").write_text(
        '<dialogues><dialogue id="guard"><line>Hola, viajero!</line><line>Sube.</line></dialogue></dialogues>')
    (root / "cell.xnb").write_bytes(b"test double")
    xnbcli = root / "mock-xnbcli"
    xnbcli.write_text("#!/bin/sh\n[ \"$1\" = unpack ] && [ -f \"$2/texture.xnb\" ] || exit 7\n"
                      f'cp "{root / "cell.png"}" "$3/texture.png"\n')
    xnbcli.chmod(0o700)
    manifest.update(version=2, title="Bosque 1", atlas=["cell.xnb"] + [None] * 11 + ["cell.png"] * 4,
                    dialogues="dialogues.xml",
                    physics={"walk": 1024, "gravity": 256, "chargeFrames": 4,
                             "jumpX": 256, "chargeX": 0, "jumpY": 768, "chargeY": 0})
    manifest["rooms"][0]["midground"] = "grass.png"
    manifest["rooms"][2].update(foreground="grass.png",
                                npcs=[{"x": 88, "y": 344, "cell": 0, "dialogue": "guard"}])
    manifest_file.write_text(json.dumps(manifest))
    external = root / "campaign.pack"
    subprocess.run(command[:-1] + [str(external), "--xnbcli", str(xnbcli)], check=True)
    external_command = command[:-1] + [str(external), "--xnbcli", str(xnbcli)]
    good_external = external.read_bytes()
    overlay = root / "grass.png"
    good_overlay = overlay.read_bytes()
    damaged_overlay = bytearray(good_overlay)
    damaged_overlay[-1] ^= 1
    for contents, expected in ((damaged_overlay, "CRC PNG"), (None, "grass.png")):
        if contents is None:
            overlay.unlink()
        else:
            overlay.write_bytes(contents)
        rejected = subprocess.run(external_command, capture_output=True, text=True)
        assert rejected.returncode != 0 and expected in rejected.stderr
        assert external.read_bytes() == good_external
    overlay.write_bytes(good_overlay)
    if fixture := os.environ.get("JUMPKINGLET_TEST_PACK"):
        Path(fixture).write_bytes(external.read_bytes())
    subprocess.run([executable, str(output), str(external)], check=True)
