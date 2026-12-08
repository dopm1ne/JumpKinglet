#!/usr/bin/env python3
"""Build a bounded local atlas for main-campaign hidden walls and the Cap pickup."""
import argparse, pathlib, xml.etree.ElementTree as ET, struct, tempfile, os, json
from PIL import Image
from pack_assets import swizzled

def build(content,converted):
    props=content/'props'; tex=converted/'textures/props'; entries=[]; report=[]
    for screen in range(1,44):
        xml=props/'hidden_walls'/f'hidden_wall{screen}.xml'
        if not xml.exists():continue
        for item in ET.parse(xml).findall('.//RaymanData'):
            name=item.findtext('texture_name'); x,y=(int(item.findtext('Position/'+p)) for p in ('X','Y'))
            im=Image.open(tex/'hidden_walls/textures'/f'{name}.xnb.png').convert('RGBA'); rects=[]
            absolute=item.findtext('use_screen_coords','false').lower()=='true'
            for e in item.findall('hitboxes/Rectangle'):
                xx,yy,w,h=[int(e.findtext(t)) for t in ('X','Y','Width','Height')];rects.append((xx+(0 if absolute else x),yy+(0 if absolute else y),w,h))
            if not rects:rects=[(x,y,*im.size)]
            if len(rects)>4:raise ValueError(name+' too many rectangles')
            entries.append((screen,name,x,y,im,rects,0,len(entries)+1));report.append({'screen':screen,'name':name,'rects':rects,'bounds_fallback':not bool(item.findall('hitboxes/Rectangle'))})
    for e in ET.parse(props/'worlditems/worlditems.xml').findall('.//WorldItemState'):
        screen=int(e.findtext('screen'));name=e.findtext('item')
        if screen>43:continue
        if name!='Cap':raise ValueError('Unmapped item '+name)
        im=Image.open(tex/'worlditems/cap.xnb.png').convert('RGBA');x=int(e.findtext('_x'))-im.width//2;y=int(e.findtext('_y'))-im.height
        entries.append((screen,name,x,y,im,[(x-3,y-3,im.width+6,im.height+6)],1,0))
    if len(entries)>9:raise ValueError('Too many tracked entries')
    atlas=Image.new('RGBA',(512,256));records=[];u=v=height=0
    for screen,name,x,y,im,rects,kind,bit in sorted(entries,key=lambda i:-i[4].height):
        if u+im.width>512:u=0;v+=height;height=0
        if v+im.height>256:raise ValueError('Atlas full')
        atlas.paste(im,(u,v));records.append(struct.pack('<5H2h3H16h',screen,u,v,*im.size,x,y,len(rects),kind,bit,*[n for rect in rects+[(0,0,0,0)]*(4-len(rects)) for n in rect]));u+=im.width;height=max(height,im.height)
    pixels=bytes(swizzled((512,256,4,0x28,atlas.tobytes('raw','BGRA')),0,256,512,True))
    return pixels+struct.pack('<2H',0x1515,len(records))+b''.join(records)+bytes((16-len(records))*52),report

def main():
    p=argparse.ArgumentParser();p.add_argument('--content',type=pathlib.Path,required=True);p.add_argument('--converted',type=pathlib.Path,required=True);p.add_argument('--data',type=pathlib.Path,default=pathlib.Path('build-fixed/game/data'));a=p.parse_args();a.data.mkdir(parents=True,exist_ok=True)
    blob,report=build(a.content,a.converted);assert len(blob)==262980
    with tempfile.NamedTemporaryFile(dir=a.data,delete=False) as f:f.write(blob);tmp=f.name
    os.replace(tmp,a.data/'special15.bin');(a.data/'special15-report.json').write_text(json.dumps(report,indent=2));print(f'{len(report)} hidden wall overlays and Cap; {len(blob)} bytes. Fallback bounds and pickup anchor experimental.')
if __name__=='__main__':main()
