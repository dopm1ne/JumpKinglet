#!/usr/bin/env python3
"""Compile ordinary XML props to a bounded native atlas. Does not touch saves or campaign packs."""
import argparse, collections, json, math, os, pathlib, struct, tempfile, xml.etree.ElementTree as ET
from PIL import Image
from pack_assets import swizzled

def main():
    p=argparse.ArgumentParser();p.add_argument('--content',type=pathlib.Path,required=True);p.add_argument('--converted',type=pathlib.Path,required=True);p.add_argument('--data',type=pathlib.Path,default=pathlib.Path('build-fixed/game/data'));a=p.parse_args()
    root=a.content/'props'; textures=a.converted/'textures/props/textures'; instances=[]; counts=collections.Counter(); a.data.mkdir(parents=True,exist_ok=True)
    for screen in range(1,44):
        f=root/f'prop{screen}.xml'
        if not f.exists():continue
        for e in ET.parse(f).findall('.//PropData'):
            name=e.findtext('type').strip();x=int(e.findtext('Position/X'));y=int(e.findtext('Position/Y'));flip=e.findtext('flipped','false').strip().lower()=='true';assert -512<=x<=512 and -512<=y<=512
            instances.append((screen,name,x,y,flip));counts[name]+=1
    settings={e.findtext('name').strip():e for e in ET.parse(root/'textures/prop_settings.xml').findall('.//PropSetting')}
    imgs=[]
    for name in counts:
        e=settings[name]; im=Image.open(textures/(name+'.xnb.png')).convert('RGBA');cx=int(e.findtext('sheet_cells/X'));cy=int(e.findtext('sheet_cells/Y'));assert cx>0 and cy>0 and im.width%cx==0 and im.height%cy==0
        durations=[float(t.text) for t in e.findall('frames/float')];n=cx*cy
        if not durations:durations=[1/float(e.findtext('fps'))]
        count=math.lcm(n,len(durations));assert count<=64 and all(math.isfinite(t) and t>0 for t in durations)
        # 1/60-second ticks, cumulative rounding to avoid 8 FPS drifting to 7.5 FPS.
        times=[]; total=0.; prior=0
        for i in range(count):
            total+=durations[i%len(durations)]*60; nxt=max(prior+1,round(total));times.append(nxt-prior);prior=nxt
        assert max(times)<=65535
        imgs.append((name,im,cx,cy,times,e.findtext('random_offset','false').strip().lower()=='true'))
    assert len(imgs)<=16 and len(instances)<=256
    canvas=Image.new('RGBA',(512,512)); types=[]; mapping={};x=y=h=0
    for name,im,cx,cy,times,random in sorted(imgs,key=lambda i:(-i[1].height,i[0])):
        if x+im.width>512:y+=h;x=h=0
        assert y+im.height<=512
        canvas.paste(im,(x,y));mapping[name]=len(types);types.append(struct.pack('<8H64H',x,y,im.width//cx,im.height//cy,cx,cy,len(times),int(random),*(times+[0]*(64-len(times)))));x+=im.width;h=max(h,im.height)
    records=[]
    for screen,name,x,y,flip in instances:records.append(struct.pack('<HHhhHH',screen,mapping[name],x,y,int(flip),0))
    pixels=bytes(swizzled((512,512,4,0x28,canvas.tobytes('raw','BGRA')),0,512,512,True))
    blob=pixels+struct.pack('<4H',len(types),len(records),0x1414,0)+b''.join(types)+bytes((16-len(types))*144)+b''.join(records)+bytes((256-len(records))*12)
    out=a.data/'props14.bin';f=tempfile.NamedTemporaryFile(dir=a.data,delete=False);f.write(blob);f.close();os.replace(f.name,out)
    report={'ordinary_prop_types':len(types),'instances':len(records),'counts':dict(counts),'main_npc_configs':[], 'other_npc_configs':[], 'hidden_wall_configs':[]}
    for f in sorted((root/'textures/old_man/lines').glob('*.xml')):
        screen=int(ET.parse(f).findtext('home_screen'));report['main_npc_configs' if screen<=43 else 'other_npc_configs'].append({'file':f.name,'screen':screen})
    for f in sorted((root/'hidden_walls').glob('*.xml')):report['hidden_wall_configs'].append(f.name)
    (a.data/'props14-report.json').write_text(json.dumps(report,indent=2));print(f'{len(types)} ordinary prop types, {len(records)} instances, {len(blob):,} bytes. NPC and hidden-wall inventory only.')
if __name__=='__main__':main()
