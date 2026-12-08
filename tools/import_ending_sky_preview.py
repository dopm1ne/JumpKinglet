#!/usr/bin/env python3
"""Build experimental split summit layers from the user's authorized local assets."""
import argparse
import hashlib
import json
import pathlib
import struct
import tempfile
from PIL import Image
from convert_xnb_texture import read_color_texture
from pack_assets import swizzled

SOURCES=(
    ('screens/background/bg43.xnb','0a8d511b4436f73d1fae19d3f36df9c1244ee40d96293e9e53f457fef172180d',False),
    ('screens/midground/43.xnb','fb4df8dfe95e9fee00029670818d0e31efd089d1d5291fac44feee1f7505e771',True),
)
def convert(root):
    out=bytearray()
    for path,sha,alpha in SOURCES:
        p=root/path
        if hashlib.sha256(p.read_bytes()).hexdigest()!=sha:raise ValueError('Source hash mismatch: '+path)
        w,h,pixels=read_color_texture(p)
        if (w,h)!=(480,360):raise ValueError('Unexpected dimensions')
        im=Image.frombytes('RGBA',(w,h),pixels)
        if not alpha:
            base=Image.new('RGBA',im.size,(0,0,0,255));base.alpha_composite(im);im=base
        tex=(w,h,4,0x28,im.tobytes('raw','BGRA'))
        for y,hh in ((0,256),(256,128)):
            out.extend(swizzled(tex,y,hh,512,alpha))
    assert len(out)==786432
    check=2166136261
    for b in out:check=((check^b)*16777619)&0xffffffff
    return struct.pack('<3I52x',0x37324b53,1,check)+out
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--content',required=True,type=pathlib.Path)
    p.add_argument('--output',required=True,type=pathlib.Path)
    p.add_argument('--report',required=True,type=pathlib.Path)
    a=p.parse_args();root=a.content.resolve()
    if any(x.resolve().is_relative_to(root) for x in (a.output,a.report)):p.error('Output must be outside source')
    b=convert(root);tmp=None
    try:
        with tempfile.NamedTemporaryFile(dir=a.output.parent,delete=False) as f:
            tmp=pathlib.Path(f.name);f.write(b)
        tmp.replace(a.output)
    finally:
        if tmp:tmp.unlink(missing_ok=True)
    a.report.write_text(json.dumps({'bytes':len(b),'sha256':hashlib.sha256(b).hexdigest(),'scope':'experimental fixed background, translated midground; not original parity','sources':[x[0] for x in SOURCES]},indent=2),encoding='utf-8')
if __name__=='__main__':main()
