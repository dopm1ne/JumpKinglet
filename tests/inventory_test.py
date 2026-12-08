import hashlib
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

with tempfile.TemporaryDirectory() as directory:
    work = Path(directory)
    source = work / "source"
    source.mkdir()

    def xnb(payload, flag=0):
        return b"XNBw" + bytes((5, flag)) + struct.pack("<I", 10 + len(payload)) + payload

    reader = b"Microsoft.Xna.Framework.Content.Texture2DReader"
    header = bytes((1, len(reader))) + reader + struct.pack("<I", 0) + bytes((0, 1))
    texture = xnb(header + struct.pack("<4I", 0, 780, 585, 1))
    (source / "level.xnb").write_bytes(texture)
    (source / "compressed.xnb").write_bytes(xnb(struct.pack("<I", 1234) + b"x", 0x80))
    (source / "unknown.xnb").write_bytes(xnb(b"?", 0xc0))
    (source / "truncated.xnb").write_bytes(xnb(b"?")[:-1])
    (source / "hero.xml").write_bytes(b"<hero/>")
    (source / "outside").symlink_to(work, target_is_directory=True)
    output = work / "inventory.json"
    command = [sys.executable, sys.argv[1], "--source", str(source), "--output", str(output)]
    subprocess.run(command, check=True)
    baseline = output.read_bytes()
    data = json.loads(baseline)
    files = {entry["path"]: entry for entry in data["files"]}
    assert len(files) == 5 and not data["errors"]
    assert files["level.xnb"]["sha256"] == hashlib.sha256(texture).hexdigest()
    assert files["level.xnb"]["xnb"]["texture"] == {
        "format_id": 0, "width": 780, "height": 585, "mipmaps": 1,
    }
    assert files["compressed.xnb"]["xnb"]["compression"] == "lzx"
    assert files["unknown.xnb"]["xnb"]["status"] == "unrecognized_header"
    assert files["truncated.xnb"]["xnb"]["status"] == "size_mismatch"
    subprocess.run(command, check=True)
    assert output.read_bytes() == baseline
    command[-1] = str(source / "forbidden.json")
    assert subprocess.run(command, capture_output=True).returncode != 0
    assert not (source / "forbidden.json").exists()
