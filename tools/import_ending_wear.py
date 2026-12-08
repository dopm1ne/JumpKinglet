#!/usr/bin/env python3
"""Build optional garment crops from local original textures.

Geometry is the existing captured EndingKing draw order. Cap/shoe placement is
a candidate using corresponding source rectangles, not captured outfit parity.
"""
import argparse
import hashlib
import json
import pathlib
import struct
import tempfile
from collections import defaultdict

from PIL import Image
from convert_xnb_texture import read_color_texture
from import_ending_actor_preview import FIRST, COUNT, DRAWS, POSES, read_geometry, pack
from pack_assets import swizzled

WIDTH, HEIGHT = 256, 512
SIZE = 537664
MAGIC = 0x3139574a

def image(path):
    w, h, data = read_color_texture(path)
    return Image.frombytes("RGBA", (w, h), data)

def build(geometry, root, base_path):
    king = defaultdict(list)
    frames = read_geometry(geometry, king)
    base = base_path.read_bytes()
    if pack(frames, root) != base:
        raise ValueError("Actor sidecar differs from locally rebuilt reference")
    keys = sorted({k for ds in frames.values() for k, _, _ in ds},
                  key=lambda k: (-k[4], -k[3], k))
    ids = {k: i for i, k in enumerate(keys)}
    eligible = {k for t in range(FIRST, FIRST + COUNT)
                for (k, _, _), is_king in zip(frames[t], king[t]) if is_king}
    cap_paths = [root / "king" / name for name in ("cap.xnb", "hat.xnb")
                 if (root / "king" / name).is_file()]
    if len(cap_paths) != 1:
        raise ValueError("Need one unambiguous local king cap.xnb or hat.xnb texture")
    paths = [cap_paths[0], root / "king" / "shoes.xnb"]
    base_image = image(root / "king" / "base.xnb")
    crops = []
    for item, path in enumerate(paths):
        src = image(path)
        if src.size != base_image.size:
            raise ValueError("Garment texture dimensions differ from base: " + path.name)
        for key in eligible:
            _, x, y, w, h = key
            crop = src.crop((x, y, x+w, y+h))
            bounds = crop.getchannel("A").getbbox()
            if bounds:
                crops.append((item, ids[key], bounds, crop.crop(bounds)))
        if not any(c[0] == item for c in crops):
            raise ValueError("No visible captured king garment crop: " + path.name)
    crops.sort(key=lambda c: (-c[3].height, -c[3].width, c[0], c[1]))
    atlas = Image.new("RGBA", (WIDTH, HEIGHT))
    poses = [[(0,)*6 for _ in range(POSES)] for _ in range(2)]
    u = v = row = 0
    for item, i, bounds, crop in crops:
        w,h = crop.size
        if u+w>WIDTH:
            v+=row; u=row=0
        if v+h>HEIGHT:
            raise ValueError("Garment atlas capacity exceeded")
        atlas.paste(crop, (u,v))
        poses[item][i] = (u,v,w,h,bounds[0],bounds[1])
        u+=w; row=max(row,h)
    flags = bytearray()
    for t in range(FIRST,FIRST+COUNT):
        if len(king[t]) != len(frames[t]):
            raise ValueError("King draw identity mismatch")
        for (key,_,_), is_king in zip(frames[t],king[t]):
            i=ids[key]
            flags.append(sum(1<<j for j in range(2)
                             if is_king and poses[j][i][2] and poses[j][i][3]))
    if len(flags)!=DRAWS or not any(f&1 for f in flags) or not any(f&2 for f in flags):
        raise ValueError("Incomplete garment coverage")
    payload=bytearray(swizzled((WIDTH,HEIGHT,4,0x28,atlas.tobytes("raw","BGRA")),
                               0,HEIGHT,WIDTH,True,True))
    for group in poses:
        for pose in group:
            payload.extend(struct.pack("<6H",*pose))
    payload.extend(flags)
    payload.extend(bytes((-len(payload))%64))
    checksum=2166136261
    for b in payload:
        checksum=((checksum^b)*16777619)&0xffffffff
    actor_checksum=struct.unpack_from("<I",base,20)[0]
    blob=struct.pack("<8I32x",MAGIC,1,actor_checksum,checksum,POSES,DRAWS,WIDTH,HEIGHT)+payload
    if len(blob)!=SIZE:
        raise ValueError("Unexpected garment sidecar size")
    return blob, {"status":"candidate", "scope":"source rectangle overlays on observed EndingKing only; original outfit capture not available",
                  "base_sha256":hashlib.sha256(base).hexdigest(),
                  "texture_sha256":{p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in paths},
                  "cap_draws":sum(bool(x&1) for x in flags),"shoe_draws":sum(bool(x&2) for x in flags),
                  "crops":len(crops),"bytes":len(blob),"sha256":hashlib.sha256(blob).hexdigest()}

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ("geometry","content","base","output","report"):
        parser.add_argument("--"+name,required=True,type=pathlib.Path)
    a=parser.parse_args()
    root=a.content.resolve()
    if a.output.resolve().is_relative_to(root) or a.report.resolve().is_relative_to(root):
        parser.error("Outputs must remain outside original content")
    try:
        blob, report=build(a.geometry,root,a.base)
        temporary=None
        try:
            with tempfile.NamedTemporaryFile(dir=a.output.parent,delete=False) as f:
                temporary=pathlib.Path(f.name); f.write(blob)
            temporary.replace(a.output)
        finally:
            if temporary: temporary.unlink(missing_ok=True)
    except (ValueError,OSError,KeyError,struct.error) as e:
        a.report.write_text(json.dumps({"status":"blocked","reason":str(e)},indent=2),encoding="utf-8")
        print("ENDING_WEAR_BLOCKED:",e)
        return 2
    a.report.write_text(json.dumps(report,indent=2),encoding="utf-8")
    print("ENDING_WEAR_CANDIDATE",len(blob))
    return 0
if __name__=="__main__":
    raise SystemExit(main())
