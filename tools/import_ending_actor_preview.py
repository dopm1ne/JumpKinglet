#!/usr/bin/env python3
"""Private local import of observed actor draw metadata; no original assets leave the PC."""
import argparse
import csv
import hashlib
import io
import json
import pathlib
import struct
import tempfile
import zipfile
from collections import defaultdict
from PIL import Image
from convert_xnb_texture import read_color_texture
from pack_assets import swizzled

FIRST,COUNT,DRAWS,POSES=3,5338,11740,63
WIDTH,HEIGHT=256,512
MAGIC=0x3732414a
CAPTURE='927a3a23666252add45db6200aa8dac8142e10ba10acdc1090e87b0043a571eb'
TEXTURES={
    'Content/king/base':('king/base.xnb','e8e9da9e500ace3e6577a968d75230a675fb0508dad0f5ded36784d3b81c7e4a'),
    'Content/king/crown':('king/crown.xnb','fbd145a0629806704243644aaa535f56b05052def49cef4df5a5e2c700c28470'),
}
ACTORS={'EndingKing','EndingBabe','EndingCherub'}
def digest(data):return hashlib.sha256(data).hexdigest()

def read_geometry(path, king_draws=None):
    frames=defaultdict(list)
    actor=None
    with zipfile.ZipFile(path) as z:
        summary=json.loads(z.read('summary.json'))
        if summary.get('capture_sha256')!=CAPTURE:raise ValueError('Unexpected reference capture')
        with z.open('draw_geometry.csv') as raw:
            for r in csv.DictReader(io.TextIOWrapper(raw,encoding='utf-8')):
                if r['event']=='actor_draw':
                    actor=r['actor_type'].rsplit('.',1)[-1]
                    actor_frame=r['frame']
                    if actor not in ACTORS:actor=None
                elif actor and r['frame']==actor_frame and r['event']=='sprite_draw':
                    texture=r['texture_name']
                    if texture not in TEXTURES:raise ValueError('Unexpected actor texture: '+texture)
                    x,y,w,h=(int(r[k]) for k in ('src_x','src_y','src_w','src_h'))
                    if min(x,y)<0 or not (1<=w<=64 and 1<=h<=64):raise ValueError('Invalid source rectangle')
                    vectors=json.loads(r['vector_args'])
                    if len(vectors)!=1 or len(vectors[0])!=2:raise ValueError('Missing draw anchor')
                    ax,ay=vectors[0]
                    qx=round((ax-float(r['pivot_x'])*w)*16)
                    qy=round((ay-float(r['pivot_y'])*h)*16)
                    if not (-32768<=qx<=32767 and -32768<=qy<=32767):raise ValueError('Q4 overflow')
                    t=int(r['relative_tick_estimate'])
                    frames[t].append(((texture,x,y,w,h),qx,qy))
                    if king_draws is not None:
                        king_draws[t].append(actor=='EndingKing' and texture=='Content/king/base')
                else:actor=None
    if set(frames)!=set(range(FIRST,FIRST+COUNT)) or sum(map(len,frames.values()))!=DRAWS or any(not 1<=len(v)<=6 for v in frames.values()):
        raise ValueError('Unexpected frame coverage or draw count')
    return frames

def pack(frames,content):
    keys=sorted({k for ds in frames.values() for k,_,_ in ds},key=lambda k:(-k[4],-k[3],k))
    if len(keys)!=POSES:raise ValueError('Unexpected unique sprite count')
    originals={}
    for key,(name,expected) in TEXTURES.items():
        path=content/name
        if digest(path.read_bytes())!=expected:raise ValueError('Original texture hash mismatch: '+name)
        w,h,pixels=read_color_texture(path)
        originals[key]=Image.frombytes('RGBA',(w,h),pixels)
    atlas=Image.new('RGBA',(WIDTH,HEIGHT))
    pose=bytearray();ids={};u=v=rowh=0
    for i,key in enumerate(keys):
        tex,x,y,w,h=key
        if u+w>WIDTH:v+=rowh;u=rowh=0
        im=originals[tex]
        if v+h>HEIGHT or x+w>im.width or y+h>im.height:raise ValueError('Atlas bounds')
        atlas.paste(im.crop((x,y,x+w,y+h)),(u,v))
        pose.extend(struct.pack('<4H',u,v,w,h));ids[key]=i
        u+=w;rowh=max(rowh,h)
    data=bytearray(swizzled((WIDTH,HEIGHT,4,0x28,atlas.tobytes('raw','BGRA')),0,HEIGHT,WIDTH,True,True))
    data.extend(pose)
    offsets=[0];draw=bytearray()
    for t in range(FIRST,FIRST+COUNT):
        for key,x,y in frames[t]:draw.extend(struct.pack('<hhH',x,y,ids[key]))
        offsets.append(offsets[-1]+len(frames[t]))
    data.extend(struct.pack('<%dH'%len(offsets),*offsets));data.extend(draw)
    data.extend(bytes((-len(data))%64))
    h=2166136261
    for b in data:h=((h^b)*16777619)&0xffffffff
    blob=struct.pack('<6I40x',MAGIC,1,COUNT,DRAWS,POSES,h)+data
    if len(blob)!=606016:raise ValueError('Unexpected sidecar size')
    return blob

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--geometry',required=True,type=pathlib.Path)
    p.add_argument('--content',required=True,type=pathlib.Path)
    p.add_argument('--output',required=True,type=pathlib.Path)
    p.add_argument('--report',required=True,type=pathlib.Path)
    a=p.parse_args()
    root=a.content.resolve()
    if a.output.resolve().is_relative_to(root) or a.report.resolve().is_relative_to(root):p.error('Output must remain outside original content')
    frames=read_geometry(a.geometry);blob=pack(frames,root)
    temp=None
    try:
        with tempfile.NamedTemporaryFile(dir=a.output.parent,delete=False) as f:
            temp=pathlib.Path(f.name);f.write(blob)
        temp.replace(a.output)
    finally:
        if temp:temp.unlink(missing_ok=True)
    a.report.write_text(json.dumps({'capture_sha256':CAPTURE,'frames':COUNT,'draws':DRAWS,'poses':POSES,'bytes':len(blob),'sha256':digest(blob),'atlas':[WIDTH,HEIGHT],'format':'RGBA8888 swizzled','coordinate_quantization':'Q4','scope':'observed base/crown geometry only; flip tint and original scene coverage unverified'},indent=2),encoding='utf-8')
    print('ACTOR_PREVIEW_READY',len(blob),'bytes')
if __name__=='__main__':main()
