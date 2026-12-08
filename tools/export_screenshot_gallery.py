#!/usr/bin/env python3
"""Export selected unretouched PSP RGB565 frames, with provenance, to a new ZIP."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import struct
from zipfile import ZipFile, ZIP_DEFLATED
import zlib

WIDTH, HEIGHT = 480, 272
FRAME_BYTES = WIDTH * HEIGHT * 2

def chunk(kind, body):
    return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body) & 0xffffffff)

def png(raw):
    if len(raw) != FRAME_BYTES:
        raise ValueError("expected a complete 480x272 RGB565 framebuffer")
    pixels = iter(struct.iter_unpack("<H", raw))
    rows = bytearray()
    for _ in range(HEIGHT):
        rows.append(0)
        for _ in range(WIDTH):
            (p,) = next(pixels)
            rows.extend(((p & 31)*255//31, ((p >> 5)&63)*255//63, ((p >> 11)&31)*255//31))
    return (b"\x89PNG\r\n\x1a\n" +
            chunk(b"IHDR", struct.pack(">IIBBBBB", WIDTH, HEIGHT, 8, 2, 0, 0, 0)) +
            chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b""))

def metadata(raw):
    result = {}
    for line in raw.decode("utf-8-sig").splitlines():
        if "=" in line:
            k, v = line.split("=", 1)
            if k in result:
                raise ValueError("duplicate metadata field")
            result[k] = v
    if not re.fullmatch(r"[0-9a-f]{40}", result.get("commit", "")):
        raise ValueError("missing source commit")
    if not re.fullmatch(r"\d+\.\d+\.\d+", result.get("release", "")):
        raise ValueError("missing release")
    if not result.get("platform") or not result.get("run_id"):
        raise ValueError("missing capture provenance")
    return {k: result[k] for k in ("commit", "release", "platform", "run_id", "pbp_sha256", "packaged_pbp_sha256") if k in result}

def export(source, output, selections):
    if not selections or len(selections) > 24:
        raise ValueError("select 1 to 24 frames")
    names = set()
    files = {}
    frames = []
    def collect(read, meta):
        for label, name in selections:
            if (not re.fullmatch(r"[a-z0-9][a-z0-9-]{0,63}", label) or label in names or
                not re.fullmatch(r"jk-shot[A-Za-z0-9_-]+\.rgb565", name)):
                raise ValueError("invalid or duplicate selection")
            names.add(label)
            raw = read(name)
            encoded = png(raw)
            files[label + ".png"] = encoded
            frames.append({"image":label+".png","source":name,
                           "raw_sha256":hashlib.sha256(raw).hexdigest(),
                           "png_sha256":hashlib.sha256(encoded).hexdigest()})
        files["PROVENANCE.json"] = json.dumps({"capture":meta,"resolution":[WIDTH,HEIGHT],
            "conversion":"PSP little-endian RGB565, direct 8-bit expansion; no retouching",
            "frames":frames}, indent=2).encode("utf-8")
    if source.is_dir():
        def read(name):
            p = source/name
            if p.is_symlink() or p.stat().st_size != FRAME_BYTES:
                raise ValueError("unexpected framebuffer file")
            return p.read_bytes()
        collect(read, metadata((source/"gallery-provenance.txt").read_bytes()))
    else:
        with ZipFile(source) as z:
            def read(name):
                info = z.getinfo(name)
                if info.file_size != FRAME_BYTES:
                    raise ValueError("unexpected framebuffer length")
                return z.read(info)
            collect(read, metadata(z.read("run-metadata.txt")))
    with ZipFile(output, "x", compression=ZIP_DEFLATED) as z:
        for name, data in files.items():
            z.writestr(name, data)
    with ZipFile(output) as z:
        if z.testzip():
            raise ValueError("gallery ZIP CRC failure")

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("source", type=Path, help="gallery PSP folder or diagnostic report ZIP")
    p.add_argument("output", type=Path)
    p.add_argument("--select", action="append", required=True, metavar="LABEL=RAW_FILE")
    a = p.parse_args()
    try:
        export(a.source, a.output, [tuple(v.split("=",1)) for v in a.select])
    except (OSError, ValueError, KeyError) as e:
        p.exit(1, str(e)+"\n")

if __name__ == "__main__":
    main()
