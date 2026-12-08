#!/usr/bin/env python3
"""Map local JKP3 sprite descriptors to exact 48x48 source crops, not guessed timings."""
import argparse,json,struct,hashlib
from pathlib import Path
from PIL import Image
AT=16+7*68+3*4096*2; DESC=AT+256*256*4
NAMES=('idle','walk','charge','rise','fall','recover','touchdown')
def audit(pack,base):
    raw=pack.read_bytes()
    if raw[:4]!=b'JKP3' or len(raw)<DESC+64*12:raise ValueError('Expected complete JKP3')
    with Image.open(base) as im:source=im.convert('RGBA')
    if source.size!=(832,384):raise ValueError('Expected original 832x384 base atlas')
    linear=bytearray(256*256*4); cursor=AT
    for y in range(0,256,8):
        for x in range(0,1024,16):
            for row in range(8):
                dest=(y+row)*1024+x;linear[dest:dest+16]=raw[cursor:cursor+16];cursor+=16
    atlas=Image.frombytes('RGBA',(256,256),bytes(linear)); crops={}; nonempty=[]
    for y in range(0,384-47,48):
        for x in range(32,832-47,48):
            crop=source.crop((x,y,x+48,y+48))
            if crop.getchannel('A').getbbox() is None:continue
            crops.setdefault(crop.tobytes(),[]).append([x,y]);nonempty.append([x,y])
    slots=[]; matched=set()
    for i in range(64):
        u,v,w,h,px,py=struct.unpack_from('<6H',raw,DESC+i*12)
        if not w or not h:continue
        if u+w>256 or v+h>256:raise ValueError(f'invalid slot {i}')
        hits=crops.get(atlas.crop((u,v,u+w,v+h)).tobytes(),[]) if (w,h)==(48,48) else []
        matched.update(tuple(a) for a in hits)
        slots.append(dict(slot=i,rect=[u,v,w,h],pivot=[px,py],source_matches=hits))
    clips={}
    for i,name in enumerate(NAMES):
        count,loop=struct.unpack_from('<2H',raw,16+i*68)
        if not 1<=count<=16:raise ValueError(f'invalid clip {name}')
        clips[name]=dict(loop=bool(loop),frames=[dict(zip(('slot','ticks'),struct.unpack_from('<2H',raw,16+i*68+4+4*j))) for j in range(count)])
    return dict(pack_sha256=hashlib.sha256(raw).hexdigest(),source_size=list(source.size),slots=slots,clips=clips,unmatched_nonempty_grid_cells=[a for a in nonempty if tuple(a) not in matched],notes=['Unmatched cells are candidates, not confirmed animations. Atlas may contain composite or unused poses.','Runtime character_animation.hpp overrides some clips; compare with recorded source rectangles before assigning timings.'])
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--pack',type=Path,default=Path('build-fixed/game/data/campaign-4.pack'));p.add_argument('--converted',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();r=audit(a.pack,a.converted/'textures/king/base.xnb.png');a.output.write_text(json.dumps(r,indent=2)+'\n');print('Mapped',sum(bool(s['source_matches']) for s in r['slots']),'slots; unmatched candidate cells:',len(r['unmatched_nonempty_grid_cells']))
if __name__=='__main__':main()
