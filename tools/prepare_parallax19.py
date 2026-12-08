#!/usr/bin/env python3
"""Compile scrolling backgrounds from locally converted assets. Never modify packs or saves."""
import argparse, pathlib, struct, xml.etree.ElementTree as ET, json, os, tempfile, array, sys
from decimal import Decimal
from PIL import Image
SCREENS=(*range(4,7),*range(14,26),*range(40,43))
PAGE=512*384*2; LIMIT=2*1024*1024

def pow2(n):return max(8,1<<(n-1).bit_length())
def swizzle(im,w,h,alpha):
    canvas=Image.new('RGBA',(w,h));canvas.paste(im,(0,0)); raw=canvas.tobytes()
    if alpha: words=array.array('H',((r>>4)|((g>>4)<<4)|((b>>4)<<8)|((a>>4)<<12) for r,g,b,a in zip(raw[::4],raw[1::4],raw[2::4],raw[3::4])))
    else: words=array.array('H',((r>>3)|((g>>2)<<5)|((b>>3)<<11) for r,g,b in zip(raw[::4],raw[1::4],raw[2::4])))
    if sys.byteorder!='little':words.byteswap()
    src=words.tobytes(); stride=w*2; out=bytearray()
    for y in range(0,h,8):
        for x in range(0,stride,16):
            for j in range(8):
                at=(y+j)*stride+x;out.extend(src[at:at+16])
    return bytes(out)
def load_image(p):
    with Image.open(p) as im:return im.convert('RGBA')
def page(im,alpha):
    if im.size!=(480,360):raise ValueError('Invalid room dimensions')
    return swizzle(im.crop((0,0,480,256)),512,256,alpha)+swizzle(im.crop((0,256,480,360)),512,128,alpha)
def build_one(textures,root,screen,cache):
    cfg=ET.parse(root/f'screens/scrolling/scroll{screen}.xml').getroot()
    speed=Decimal(cfg.findtext('scroll_speed')); default_front=cfg.findtext('foreground','false').lower()=='true'
    bg=Image.new('RGBA',(480,360),(0,0,0,255)); path=textures/f'screens/background/bg{screen}.xnb.png'
    if path.is_file():bg.alpha_composite(load_image(path))
    mid=load_image(textures/f'screens/midground/{screen}.xnb.png')
    blob=bytearray(page(bg,False)+page(mid,True)); entries=[]; refs={}; report=[]
    for layer in cfg.findall('layers/Layer'):
        name=layer.findtext('texture'); assert name and pathlib.Path(name).name==name
        if name not in cache:
            im=load_image(textures/f'screens/scrolling/textures/{name}.xnb.png'); w,h=im.size; tw,th=pow2(w),pow2(h)
            if max(tw,th)>512:raise ValueError(f'{name}: oversize')
            cache[name]=(w,h,tw,th,swizzle(im,tw,th,True))
        w,h,tw,th,pixels=cache[name];anim=layer.find('animation');cx=cy=1;fps=0
        if anim is not None:
            cx=int(anim.findtext('sheet_cells/X'));cy=int(anim.findtext('sheet_cells/Y'));fps=int(anim.findtext('fps'))
            if list(anim.findall('frames/*')):raise ValueError('Explicit animation frames require importer extension')
        if not 1<=cx<=8 or not 1<=cy<=8 or not 0<=fps<=60 or w%cx or h%cy:raise ValueError('Invalid atlas grid')
        if layer.findtext('direction','Horizontal')!='Horizontal':raise ValueError('Unexpected direction')
        mode=layer.findtext('layer_mode');front=default_front if mode is None else {'Background':False,'Foreground':True}[mode]
        if name not in refs:refs[name]=len(blob);blob.extend(pixels)
        pos=int(layer.findtext('position')); milli=int(speed*Decimal(layer.findtext('scroll_multiplier'))*1000)
        if not -512<=pos<=512 or abs(milli)>100000:raise ValueError('Invalid layer position/speed')
        entries.append(struct.pack('<8I2i2I',refs[name],tw,th,w//cx,h//cy,cx,cy,fps,pos,milli,int(front),0));report.append(dict(texture=name,position=pos,speed=milli/1000,fps=fps,frames=cx*cy,front=front))
    if not 1<=len(entries)<=8 or len(blob)>LIMIT:raise ValueError(f'Screen {screen} exceeds resource budget')
    header=struct.pack('<4s3I',b'JK19',screen,len(entries),len(blob))+b''.join(entries);header=header.ljust(512,b'\0')
    return header+blob,report

def atomic(path,data):
    with tempfile.NamedTemporaryFile(dir=path.parent,delete=False) as f:f.write(data); name=f.name
    os.replace(name,path)

def main():
    p=argparse.ArgumentParser();p.add_argument('--converted',type=pathlib.Path,required=True);p.add_argument('--content',type=pathlib.Path,required=True);p.add_argument('--data',type=pathlib.Path,default=pathlib.Path('build-fixed/game/data'));a=p.parse_args()
    a.data.mkdir(parents=True,exist_ok=True); cache={}; results=[]; report={}
    for s in SCREENS:
        data,rows=build_one(a.converted/'textures',a.content,s,cache);results.append((s,data));report[s]={'bytes':len(data),'layers':rows}
    for s,data in results:atomic(a.data/f'parallax19-{s:02}.bin',data)
    atomic(a.data/'parallax19-report.json',json.dumps(report,indent=2).encode())
    print(f'{len(results)} screens; {sum(len(r["layers"]) for r in report.values())} layers; {len(cache)} unique textures; max {max(len(d) for _,d in results)/1024**2:.2f} MiB per screen; {sum(len(d) for _,d in results)/1024**2:.2f} MiB total. Packs/saves unchanged.')
if __name__=='__main__':main()
