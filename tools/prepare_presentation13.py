#!/usr/bin/env python3
"""Prepare optional local presentation assets, without modifying packs or saves."""
import argparse, pathlib, subprocess, struct, json, xml.etree.ElementTree as ET, os, tempfile
from PIL import Image
from pack_assets import swizzled
from compress_audio12 import convert

def rgba(p):
    with Image.open(p) as im:return im.convert('RGBA')
def tex(im,w,h):
    canvas=Image.new('RGBA',(w,h));canvas.paste(im,(0,0));return bytes(swizzled((w,h,4,0x28,canvas.tobytes('raw','BGRA')),0,h,w,True))
def put(p,b):
    with tempfile.NamedTemporaryFile(dir=p.parent,delete=False) as f:f.write(b);tmp=f.name
    os.replace(tmp,p)
def main():
    p=argparse.ArgumentParser();p.add_argument('--converted',type=pathlib.Path,required=True);p.add_argument('--content',type=pathlib.Path,required=True);p.add_argument('--data',type=pathlib.Path,default=pathlib.Path('build-fixed/game/data'));p.add_argument('--dialogues',type=pathlib.Path,help='Optional JSON map of localization keys to authorized English text');a=p.parse_args();a.data.mkdir(parents=True,exist_ok=True);t=a.converted/'textures';c=a.content
    water=rgba(t/'props/textures/1_water.xnb.png');assert water.size==(442,150)
    put(a.data/'water13.bin',b''.join(tex(water.crop((0,i*75,442,(i+1)*75)),512,128) for i in range(2)))
    snow=rgba(t/'particles/snow/snow0.xnb.png');assert snow.size==(120,120);put(a.data/'snow13.bin',tex(snow,128,128))
    # Main campaign NPCs with known home screens; use source animation timing and position, not invented dialogue.
    atlas=Image.new('RGBA',(256,128));records=[];report=[];translations=json.loads(a.dialogues.read_text()) if a.dialogues else {}
    for name,u,v in [('old_man',0,0),('hermit',96,0),('skeleton',192,0)]:
        r=ET.parse(c/f'props/textures/old_man/lines/{name}_quotes.xml').getroot();im=rgba(t/f'props/textures/old_man/{name}.xnb.png');cx=int(r.findtext('sprite_cells/X'));cy=int(r.findtext('sprite_cells/Y'));w=im.width//cx;h=im.height//cy;assert u+im.width<=256 and v+im.height<=128 and w*cx==im.width and h*cy==im.height;atlas.paste(im,(u,v));frames=[]
        for f in r.findall('busy_animation/frames/AnimationFrame'):
            i=int(f.findtext('sprite_index'));duration=max(1,round(float(f.findtext('duration'))*60));assert 0<=i<cx*cy;frames.append((u+i%cx*w,v+i//cx*h,duration))
        if not frames:frames=[(u,v,60)]
        assert len(frames)<=16
        keys=[s.text.strip() for s in r.findall('intro_quote/lines/string') if s.text];lines=[]
        if keys and all(k in translations for k in keys):
            import textwrap
            for k in keys:lines+=textwrap.wrap(translations[k].upper(),width=27)
        # Only fully fitting intro quotes are enabled; no silent truncation.
        if len(lines)>3 or any(not line.isascii() for line in lines):lines=[]
        x=int(r.findtext('position/X'));y=int(r.findtext('position/Y'));screen=int(r.findtext('home_screen'));rec=struct.pack('<8H',screen,x,y,w,h,len(frames),len(lines),0)+b''.join(struct.pack('<3H',*f) for f in frames)+bytes((16-len(frames))*6)+b''.join(s.encode('ascii')+bytes(28-len(s)) for s in lines)+bytes((3-len(lines))*28);assert len(rec)==196;records.append(rec);report.append({'name':name,'screen':screen,'position':[x,y],'animation_frames':len(frames),'dialogue_keys':keys,'dialogue_enabled':bool(lines)})
    put(a.data/'npc13.bin',tex(atlas,256,128)+b''.join(records));(a.data/'npc13-report.json').write_text(json.dumps(report,indent=2))
    menu=a.converted/'audio/audio/music/menu loop';dst=a.data/'menu13.music.pcm'
    def pcm(src):return subprocess.check_output(['ffmpeg','-nostdin','-loglevel','error','-i',str(src),'-ac','2','-ar','44100','-f','s16le','-'])
    intro=pcm(menu/'menu_intro.xnb.wav');loop=pcm(menu/'menu_loop.xnb.wav');assert intro and loop and len(intro)%4==0 and len(loop)%4==0
    put(dst,intro+loop);put(a.data/'menu13.loop',struct.pack('<I',len(intro)//4));convert(dst,dst.with_suffix('.jka'))
    logo=rgba(t/'title_logo.xnb.png');art=a.data/'xmb13';art.mkdir(exist_ok=True)
    for name,size in [('ICON0.PNG',(144,80)),('PIC1.PNG',(480,272))]:
        canvas=Image.new('RGBA',size,(0,0,0,255));img=logo.copy();img.thumbnail((size[0]-12,size[1]-12),Image.Resampling.NEAREST);canvas.alpha_composite(img,((size[0]-img.width)//2,(size[1]-img.height)//2));canvas.convert('RGB').save(art/name)
    print('Prepared water, snow, 3 NPCs, menu audio, ICON0/PIC1. Dialogue keys exported to npc13-report.json; no untranslated dialogue fabricated.')
if __name__=='__main__':main()
