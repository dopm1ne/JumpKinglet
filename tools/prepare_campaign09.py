#!/usr/bin/env python3
"""Build a local 43-screen exploration preview, reusing the validated JKP3 character and physics."""
import argparse, collections, pathlib, struct, shutil, sys, os, tempfile
from PIL import Image, ImageDraw, ImageFont
from pack_assets import swizzled

PREFIX = 16 + 7*68 + 3*4096*2 + 256*256*4 + 64*12
PROFILE = (358,66,2560,2560,12,36,896,0,1,62,128)
PAGE = 512*384*2

def rgba(path, size):
    with Image.open(path) as im:
        if im.size != size: raise ValueError(f'{path}: expected {size}, got {im.size}')
        return im.convert('RGBA')

def psp(im, width, heights, alpha):
    tex = (im.width,im.height,4,0x28,im.tobytes('raw','BGRA'))
    out = bytearray(); y = 0
    for height in heights:
        out.extend(swizzled(tex,y,height,width,alpha)); y+=height
    return out

def add_bonfire(prefix,textures):
    out=bytearray(prefix); atlas_at=7*68+3*4096*2; desc=atlas_at+256*256*4
    occupied=[struct.unpack_from('<6H',out,desc+i*12) for i in range(64)]
    if any(occupied[i][2] for i in (28,29,30)): raise ValueError('Required atlas slots already used')
    image=rgba(textures/'props/textures/Bonfire.xnb.png',(96,32))
    for i in range(3):
        u,v=i*32,192
        if any(w and u<x+w and u+32>x and v<y+h and v+32>y for x,y,w,h,_,_ in occupied): raise ValueError('Bonfire atlas rectangle overlaps')
        struct.pack_into('<6H',out,desc+(28+i)*12,u,v,32,32,0,0)
        for y in range(32):
            for x in range(32):
                yy,xx=v+y,(u+x)*4
                off=atlas_at+(yy//8)*1024*8+(xx//16)*128+(yy%8)*16+xx%16
                out[off:off+4]=bytes(image.getpixel((i*32+x,y)))
    return out

def build(source, textures, count=43):
    old=source.read_bytes()
    if len(old)<PREFIX+68: raise ValueError('Source package truncated')
    magic,n,_,_=struct.unpack_from('<4sIII',old)
    if magic!=b'JKP3' or not 1<=n<=64: raise ValueError('Requires JKP3 source')
    off=PREFIX+3*n*45*8
    if len(old)<off+68+n*412: raise ValueError('Truncated metadata')
    if struct.unpack_from('<11i',old,off+24)!=PROFILE: raise ValueError('Source must be the validated physics B campaign (usually slot 2)')
    flags=[struct.unpack_from('<I',old,off+68+i*372)[0] for i in range(n)]
    if any(v not in (0,1) for v in flags) or len(old)!=off+68+n*412+PAGE*(n+sum(flags)): raise ValueError('Invalid JKP3 size')
    atlas=rgba(textures/'level.xnb.png',(780,585))
    maps=[]; fronts=[]; backgrounds=[]; unsupported=collections.Counter()
    # Screen numbers start at 1; atlas is column-major, top to bottom.
    for screen in range(count,0,-1):
        ix,iy=divmod(screen-1,13); crop=atlas.crop((ix*60,iy*45,ix*60+60,iy*45+45)); px=crop.load()
        masks=[]
        for y in range(45):
            bits=0
            for x in range(60):
                r,g,b,a=px[x,y]
                if not a: continue
                if (r,g,b,a)==(0,0,0,255): bits|=1<<x
                else:
                    unsupported[(screen,r,g,b,a)]+=1
                    # Visual exploration fallback, not original slope/ice/snow behaviour.
                    if (r,g,b,a) in ((255,0,0,255),(255,255,0,255),(0,255,255,255)): bits|=1<<x
            masks.append(bits)
        maps.extend(masks)
        base=Image.new('RGBA',(480,360),(0,0,0,255))
        bg=textures/f'screens/background/bg{screen}.xnb.png'
        if bg.is_file(): base.alpha_composite(rgba(bg,(480,360)))
        mid=rgba(textures/f'screens/midground/{screen}.xnb.png',(480,360))
        base.alpha_composite(mid)
        backgrounds.append(psp(base,512,(256,128),False))
        fg=textures/f'screens/foreground/fg{screen}.xnb.png'
        fronts.append(psp(rgba(fg,(480,360)),512,(256,128),True) if fg.is_file() else None)
    # First-room floor is 328 logical px. Spawn at the central clear floor.
    x,y=232,(count-1)*360+304
    def solid(col,row): return row<0 or row>=count*45 or col<0 or col>=60 or bool(maps[row]&(1<<col))
    if any(solid(c,r) for c in range(x//8,(x+15)//8+1) for r in range(y//8,(y+23)//8+1)) or not any(solid(c,(y+24)//8) for c in range(x//8,(x+15)//8+1)):
        raise ValueError('Spawn not supported; no package written')
    data=bytearray(struct.pack('<4sIII',b'JKP3',count,x,y));data.extend(add_bonfire(old[16:PREFIX], textures));data.extend(struct.pack(f'<{len(maps)}Q',*maps));data.extend(bytes(len(maps)*16));data.extend(struct.pack('<24s11i',b'MAIN BABE EXPLORATION',*PROFILE));
    for fg in fronts: data.extend(struct.pack('<I',bool(fg))+bytes(368))
    data.extend(bytes((count-1)*40)); data.extend(struct.pack("<5H",154,298,28,3,6)+bytes(30)); data.extend(b''.join(backgrounds));data.extend(b''.join(f for f in fronts if f is not None))
    return bytes(data),unsupported

def ui(textures,font):
    logo=Image.new('RGBA',(512,128)); logo.alpha_composite(rgba(textures/'title_logo.xnb.png',(392,111)))
    result={'title-logo.rgba4444':bytes(psp(logo,512,(128,),True))}
    if font and font.is_file():
        f=ImageFont.truetype(str(font),13); atlas=Image.new('RGBA',(256,128)); d=ImageDraw.Draw(atlas)
        for c in range(32,127):
            idx=c-32; x=idx%16*16; y=idx//16*16
            box=d.textbbox((0,0),chr(c),font=f); w,h=box[2]-box[0],box[3]-box[1]
            if w>16 or h>16: raise ValueError(f'Glyph too big: {chr(c)}')
            d.text((x+(16-w)//2-box[0],y+(16-h)//2-box[1]),chr(c),font=f,fill=(255,255,255,255))
        result['ui-font.rgba4444']=bytes(psp(atlas,256,(128,),True))
    return result

def main():
    import json
    p=argparse.ArgumentParser(); p.add_argument('--converted',type=pathlib.Path,required=True); p.add_argument('--data',type=pathlib.Path,default=pathlib.Path('build-fixed/game/data')); p.add_argument('--source-slot',type=int,default=2); p.add_argument('--target-slot',type=int,default=4); a=p.parse_args()
    if not 1<=a.source_slot<=8 or not 1<=a.target_slot<=8 or a.source_slot==a.target_slot: p.error('Invalid slots')
    data=a.data; src=data/f'campaign-{a.source_slot}.pack'; dst=data/f'campaign-{a.target_slot}.pack'; music=data/f'campaign-{a.source_slot}.music.pcm'; music_dst=data/f'campaign-{a.target_slot}.music.pcm'
    if dst.exists() or music_dst.exists():p.error('Target exists; choose an empty slot')
    pack,unknown=build(src,a.converted/'textures'); created=[]
    try:
        with dst.open('xb') as f:created.append(dst); f.write(pack)
        if music.is_file():
            with music_dst.open('xb') as f, music.open('rb') as g:created.append(music_dst);shutil.copyfileobj(g,f)
        report=data/f'campaign-{a.target_slot}.report.json'; report.write_text(json.dumps({'rooms':43,'special_cells':[{'screen':k[0],'rgba':k[1:],'count':v} for k,v in sorted(unknown.items())]},indent=2))
    except BaseException:
        for path in created:path.unlink(missing_ok=True)
        raise
    default=data/'default-campaign.txt'; backup=data/'default-campaign.pre09.txt'
    if default.exists() and not backup.exists():shutil.copy2(default,backup)
    default.write_text(f'{a.target_slot}\n'); print(f'{dst}: {len(pack)} bytes, 43 screens, animated bonfire. SPECIAL BLOCKS APPROXIMATED; use noclip for exploration.')
if __name__=='__main__': main()
