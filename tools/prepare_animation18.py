#!/usr/bin/env python3
"""Import three more original local poses, without changing physics, geometry or save identity."""
import argparse, pathlib, struct, shutil, tempfile, os
from PIL import Image
AT=16+7*68+3*4096*2; DESC=AT+256*256*4

def build(data, image):
    if data[:4]!=b'JKP3' or len(data)<DESC+64*12 or struct.unpack_from('<H',data,20)[0]!=19:raise ValueError('Requires original-character JKP3')
    if image.size!=(832,384):raise ValueError('Unexpected base atlas dimensions')
    out=bytearray(data); rects=[struct.unpack_from('<6H',out,DESC+12*i) for i in range(64)]
    if all(rects[i][2]==48 for i in (32,33,34)):return bytes(out)
    if any(rects[i][2] for i in (32,33,34)):raise ValueError('Slots 32-34 already used; refusing overwrite')
    used=[r[:4] for r in rects if r[2]]
    for slot, source_x in zip((32,33,34),(272,320,368)):
        pose=image.convert('RGBA').crop((source_x,96,source_x+48,144))
        if pose.getbbox() is None:raise ValueError('Empty pose')
        available=next(((x,y) for y in range(0,209,8) for x in range(0,209,4) if not any(x<ox+ow and x+48>ox and y<oy+oh and y+48>oy for ox,oy,ow,oh in used)),None)
        if available is None:raise ValueError('No atlas space')
        u,v=available;used.append((u,v,48,48))
        for y in range(48):
            for x in range(48):
                yy,xx=v+y,(u+x)*4;off=AT+(yy//8)*1024*8+(xx//16)*128+(yy%8)*16+xx%16
                out[off:off+4]=bytes(pose.getpixel((x,y)))
        struct.pack_into('<6H',out,DESC+12*slot,u,v,48,48,24,48)
    assert out[DESC+64*12:]==data[DESC+64*12:]
    return bytes(out)

def main():
    p=argparse.ArgumentParser();p.add_argument('--converted',type=pathlib.Path,required=True);p.add_argument('--data',type=pathlib.Path,default=pathlib.Path('build-fixed/game/data'));p.add_argument('--slot',type=int,default=4,choices=range(1,9));a=p.parse_args()
    f=a.data/f'campaign-{a.slot}.pack';original=f.read_bytes();patched=build(original,Image.open(a.converted/'textures/king/base.xnb.png'))
    if patched==original:print('Already prepared:',f);return
    backup=f.with_suffix('.pack.pre-animation18');
    if not backup.exists():shutil.copy2(f,backup)
    with tempfile.NamedTemporaryFile(dir=f.parent,delete=False) as tmp:tmp.write(patched);name=tmp.name
    os.replace(name,f);print('3 local poses added; geometry, physics and pack size unchanged:',f)
if __name__=='__main__':main()
