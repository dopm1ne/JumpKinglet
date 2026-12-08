#!/usr/bin/env python3
"""Compile local collision atlas to compact masks. No game assets in the patch."""
import argparse, collections, pathlib, struct, json, os, tempfile
from PIL import Image
MATERIALS=13
COLORS={(0,0,0):0,(0,255,255):5,(255,255,0):6,(255,106,0):8,(0,255,0):9,(255,255,255):10,(0,170,170):11}
# Additional material values require explicit verification rather than guessing.
SUPPORT={(0,0,0),(128,128,128),(0,255,255),(255,255,0),(255,106,0)}
PREFIX=16+7*68+3*4096*2+256*256*4+64*12

def fingerprint(data,n,x,y):
    h=2166136261
    for v in (n,x*256,y*256):
        for b in struct.pack('<I',v):h=((h^b)*16777619)&0xffffffff
    for b in data[PREFIX:PREFIX+n*45*8]:h=((h^b)*16777619)&0xffffffff
    return h

def compile_masks(pack,image):
    magic,n,x,y=struct.unpack_from('<4sIII',pack)
    if magic!=b'JKP3' or n!=43:raise ValueError('Requires the 43-room JKP3 pack')
    if image.size!=(780,585):raise ValueError('Unexpected collision atlas dimensions')
    grid=[]
    for screen in range(n,0,-1):
        x0,y0=divmod(screen-1,13);im=image.crop((x0*60,y0*45,x0*60+60,y0*45+45));pixels=list(im.getdata());grid.extend([pixels[i:i+60] for i in range(0,len(pixels),60)])
    masks=[[0]*(n*45) for _ in range(MATERIALS)]; unknown=collections.Counter();counts=collections.Counter()
    def support(c,r):return 0<=c<60 and 0<=r<len(grid) and grid[r][c][3]==255 and grid[r][c][:3] in SUPPORT
    for r,row in enumerate(grid):
        for c,rgba in enumerate(row):
            if not rgba[3]:continue
            color=rgba[:3];bit=1<<c
            if rgba[3]!=255:unknown[(n-r//45,*rgba)]+=1;continue
            if color==(255,0,0):
                l,rr,u,d=(support(c-1,r),support(c+1,r),support(c,r-1),support(c,r+1))
                if l!=rr and u!=d:
                    k=(1 if rr else 2) if d else (3 if l else 4)
                    masks[k][r]|=bit;counts[k]+=1
                else:unknown[(n-r//45,*rgba)]+=1;masks[0][r]|=bit # conservative solid for unresolved slope
            elif color==(128,128,128):counts['fake']+=1
            elif color in COLORS:
                k=COLORS[color];masks[k][r]|=bit;counts[k]+=1
                if k in (5,6,7,8):masks[0][r]|=bit
            else:unknown[(n-r//45,*rgba)]+=1
    body=b''.join(struct.pack(f'<{n*45}Q',*a) for a in masks)
    # FNV checksum over body for corruption detection.
    h=2166136261
    for b in body:h=((h^b)*16777619)&0xffffffff
    return struct.pack('<4sIIII',b'JKT1',n,fingerprint(pack,n,x,y),MATERIALS,h)+body,counts,unknown

def main():
    p=argparse.ArgumentParser();p.add_argument('--converted',type=pathlib.Path,required=True);p.add_argument('--data',type=pathlib.Path,default=pathlib.Path('build-fixed/game/data'));p.add_argument('--slot',type=int,default=4,choices=range(1,9));a=p.parse_args();src=a.data/f'campaign-{a.slot}.pack';dst=src.with_suffix('.terrain12');b,c,u=compile_masks(src.read_bytes(),Image.open(a.converted/'textures/level.xnb.png').convert('RGBA'))
    with tempfile.NamedTemporaryFile(dir=a.data,delete=False) as f:f.write(b);temp=f.name
    os.replace(temp,dst);report={'materials':{str(k):v for k,v in c.items()},'unresolved':[{'screen':k[0],'rgba':k[1:],'cells':v} for k,v in sorted(u.items())]};dst.with_suffix('.terrain12.json').write_text(json.dumps(report,indent=2));print(f'{dst}: {len(b):,} B. {sum(u.values())} unresolved cells (ambiguous slopes remain solid; other unknowns remain non-solid). Experimental profile.');print(json.dumps(report,indent=2))
if __name__=='__main__':main()
