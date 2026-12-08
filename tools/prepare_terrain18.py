#!/usr/bin/env python3
"""Audit missing support, ambiguous slopes and inter-campaign portal markers. Default is report-only."""
import argparse, pathlib, struct, json, collections, tempfile, shutil, os
from PIL import Image
from prepare_terrain12 import compile_masks, SUPPORT

def audit(pack,im,experimental=False):
    im=im.convert('RGBA');base,_,_=compile_masks(pack,im);n=43;grid=[]
    for s in range(n,0,-1):
        x,y=divmod(s-1,13);p=list(im.crop((x*60,y*45,x*60+60,y*45+45)).getdata());grid.extend([p[i:i+60] for i in range(0,len(p),60)])
    masks=bytearray(base);cells=[]
    def support(c,r):return 0<=c<60 and 0<=r<len(grid) and grid[r][c][3]==255 and grid[r][c][:3] in SUPPORT
    for r,row in enumerate(grid):
        for c,p in enumerate(row):
            screen=n-r//45;rec={'screen':screen,'x':c,'y':r%45,'rgba':list(p)}
            if p==(255,0,0,255):
                l,rr,u,d=(support(c-1,r),support(c+1,r),support(c,r-1),support(c,r+1))
                if l!=rr and u!=d:continue
                missing=not ((l or rr) and (u or d));rec['kind']='slope_missing_support' if missing else 'slope_ambiguous';rec['support']=[l,rr,u,d];rec['action']='keep_solid'
                if missing and experimental:
                    off=20+r*8;v=struct.unpack_from('<Q',masks,off)[0];struct.pack_into('<Q',masks,off,v&~(1<<c));rec['action']='experimental_non_solid'
                cells.append(rec)
            elif p[3]==255 and p[1]==0 and p[2]==255 and 0<p[0]<256:
                rec.update(kind='portal',target_screen=p[0],action='defer_cross_campaign' if p[0]>43 else 'defer_teleport');cells.append(rec)
    h=2166136261
    for b in masks[20:]:h=((h^b)*16777619)&0xffffffff
    struct.pack_into('<I',masks,16,h)
    return bytes(masks),{'counts':dict(collections.Counter(c['kind'] for c in cells)),'actions':dict(collections.Counter(c['action'] for c in cells)),'cells':cells,'experimental':experimental}

def main():
    p=argparse.ArgumentParser();p.add_argument('--converted',type=pathlib.Path,required=True);p.add_argument('--data',type=pathlib.Path,default=pathlib.Path('build-fixed/game/data'));p.add_argument('--slot',type=int,default=4,choices=range(1,9));p.add_argument('--experimental-missing-support',action='store_true');a=p.parse_args()
    f=a.data/f'campaign-{a.slot}.pack';dst=f.with_suffix('.terrain12');im=Image.open(a.converted/'textures/level.xnb.png');blob,report=audit(f.read_bytes(),im,a.experimental_missing_support)
    f.with_suffix('.terrain18-report.json').write_text(json.dumps(report,indent=2));print(report['counts'],report['actions'])
    if a.experimental_missing_support:
        if not dst.is_file():raise ValueError('Existing sidecar required for rollback')
        baseline,_,_=compile_masks(f.read_bytes(),im.convert('RGBA'))
        if dst.read_bytes() not in (baseline,blob):raise ValueError('Existing terrain differs from known baseline; refusing overwrite')
        backup=dst.with_suffix('.terrain12.pre18');
        if not backup.exists():shutil.copy2(dst,backup)
        with tempfile.NamedTemporaryFile(dir=dst.parent,delete=False) as tmp:tmp.write(blob);name=tmp.name
        os.replace(name,dst);print('Experimental terrain activated; backup:',backup)
    else: print('Audit only. Existing terrain and saves untouched.')
if __name__=='__main__':main()
