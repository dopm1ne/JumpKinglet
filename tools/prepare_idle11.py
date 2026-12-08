#!/usr/bin/env python3
"""Add one idle pose from a local, authorized PNG without changing campaign geometry or physics."""
import argparse,pathlib,struct,os,shutil,tempfile
from PIL import Image

def build(data, img):
    if len(data)<300000 or data[:4]!=b'JKP3': raise ValueError('Requires JKP3 character pack')
    at=16+7*68+3*4096*2; desc=at+256*256*4
    if struct.unpack_from('<H',data,16+4)[0]!=19: raise ValueError('Not an original-character pack')
    used=[struct.unpack_from('<6H',data,desc+i*12) for i in range(64)]
    u,v=112,160
    if used[31][2]: raise ValueError('Slot 31 already used')
    if any(w and u<x+w and u+48>x and v<y+h and v+48>y for x,y,w,h,_,_ in used): raise ValueError('Atlas overlap')
    if img.size!=(832,384): raise ValueError('Unexpected original atlas size')
    pose=img.convert('RGBA').crop((224,144,272,192)); out=bytearray(data)
    if pose.getbbox() is None: raise ValueError('Empty idle pose')
    for y in range(48):
        for x in range(48):
            yy,xx=v+y,(u+x)*4; off=at+(yy//8)*1024*8+(xx//16)*128+(yy%8)*16+xx%16
            out[off:off+4]=bytes(pose.getpixel((x,y)))
    struct.pack_into('<6H',out,desc+31*12,u,v,48,48,24,48)
    return out

def main():
    p=argparse.ArgumentParser();p.add_argument('--converted',type=pathlib.Path,required=True);p.add_argument('--data',type=pathlib.Path,default=pathlib.Path('build-fixed/game/data'));a=p.parse_args()
    im=Image.open(a.converted/'textures/king/base.xnb.png')
    count=0
    for file in sorted(a.data.glob('campaign-*.pack')):
        original=file.read_bytes()
        if original[:4]!=b'JKP3' or len(original)<300000 or struct.unpack_from('<H',original,20)[0]!=19: continue
        backup=file.with_suffix('.pack.pre-idle11')
        if backup.exists(): print('Already prepared:',file);continue
        patched=build(original,im);shutil.copy2(file,backup)
        with tempfile.NamedTemporaryFile(dir=a.data,delete=False) as f: f.write(patched);temp=f.name
        os.replace(temp,file);count+=1;print('Idle pose added:',file)
    print('Updated',count,'campaign(s). Physics and maps unchanged.')
if __name__=='__main__':main()
