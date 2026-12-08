#!/usr/bin/env python3
"""Import flight frames from the user's local converted resources only."""
import argparse, os, tempfile
from pathlib import Path
from PIL import Image
from prepare_parallax19 import swizzle

def compile_art(src):
    with Image.open(src) as im:
        if im.size != (144,128): raise ValueError(f"Expected 144x128 raven atlas, got {im.size}")
        return swizzle(im.convert("RGBA").crop((0,64,144,128)),256,64,True)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--converted",type=Path,required=True)
    p.add_argument("--data",type=Path,default=Path("build-fixed/game/data"))
    a=p.parse_args();src=a.converted/"textures/props/textures/raven/raven.xnb.png"
    out=compile_art(src); assert len(out)==32768
    a.data.mkdir(parents=True,exist_ok=True); dst=a.data/"raven210.bin"
    with tempfile.NamedTemporaryFile(dir=a.data,delete=False) as f:
        f.write(out); tmp=Path(f.name)
    try: os.replace(tmp,dst)
    finally: tmp.unlink(missing_ok=True)
    print(f"Flight atlas generated locally: {dst} ({len(out)} bytes)")
if __name__=="__main__": main()
