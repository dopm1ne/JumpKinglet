#!/usr/bin/env python3
"""Build native UI texture and metrics from user-exported SpriteFont ZIP."""
import argparse, io, json, math, os, pathlib, struct, tempfile, zipfile
from PIL import Image
from pack_assets import swizzled

NAMES=('sf_alkhemikal','sf_double_homicide','sf_litter_lover2_bold','sf_microserif','sf_pixolde','sf_pixolde_bold','sf_small')

def build(archive, name):
    with zipfile.ZipFile(archive) as z:
        matches=[n for n in z.namelist() if pathlib.PurePosixPath(n).name==name+'.json']
        if len(matches)!=1: raise ValueError('Missing or ambiguous font '+name)
        j=json.loads(z.read(matches[0])); png=matches[0][:-5]+'.png'
        with Image.open(io.BytesIO(z.read(png))) as im:
            im=im.convert('RGBA')
    if im.size!=(j['width'],j['height']) or im.width>128 or im.height>256: raise ValueError('Unexpected atlas dimensions')
    atlas=Image.new('RGBA',(128,256)); atlas.paste(im,(0,0))
    glyphs={g['char']:g for g in j['glyphs']}
    if len(glyphs)!=len(j['glyphs']): raise ValueError('Duplicate glyph')
    def integer(v):
        if not math.isfinite(v) or v!=int(v) or not -32768<=v<=32767: raise ValueError('Nonintegral/out-of-range metric')
        return int(v)
    result=bytearray()
    for code in range(32,127):
        g=glyphs[chr(code)]; x,y,w,h=map(integer,g['rect']); cx,cy,_,_=map(integer,g['crop']); left,body,right=map(integer,g['kerning']); spacing=integer(j['spacing'])
        if min(x,y,w,h)<0 or x+w>im.width or y+h>im.height: raise ValueError('Glyph outside texture')
        result.extend(struct.pack('<10h',x,y,w,h,cx,cy,left,body,right,spacing))
    tex=swizzled((128,256,4,0x28,atlas.tobytes('raw','BGRA')),0,256,128,True)
    assert len(tex)==65536 and len(result)==1900
    return bytes(tex)+bytes(result)

def main():
    p=argparse.ArgumentParser();p.add_argument('archive',type=pathlib.Path);p.add_argument('--font',choices=NAMES,default='sf_pixolde');p.add_argument('--data',type=pathlib.Path,default=pathlib.Path('build-fixed/game/data'));a=p.parse_args()
    blob=build(a.archive,a.font);a.data.mkdir(parents=True,exist_ok=True);dst=a.data/'ui-spritefont11.bin'
    with tempfile.NamedTemporaryFile(dir=a.data,delete=False) as f:
        f.write(blob); tmp=f.name
    os.replace(tmp,dst);print(f'{a.font}: 95 ASCII glyphs, {len(blob)} bytes -> {dst}')
if __name__=='__main__':main()
