#!/usr/bin/env python3
"""Inventory animation, localization and special events for subsequent validation; no assets modified."""
import argparse,pathlib,xml.etree.ElementTree as ET,json,collections,struct
p=argparse.ArgumentParser();p.add_argument('--content',type=pathlib.Path,required=True);p.add_argument('--data',type=pathlib.Path,default=pathlib.Path('build-fixed/game/data'));a=p.parse_args();c=a.content;out={};a.data.mkdir(parents=True,exist_ok=True)
keys=set();npcs=[]
for f in sorted((c/'props/textures/old_man').rglob('*.xml')):
 r=ET.parse(f).getroot();screen=r.findtext('home_screen');clips={}
 for node in r:
  frames=node.findall('frames/AnimationFrame')
  if frames:clips[node.tag]=[{'frame':int(x.findtext('sprite_index')),'seconds':float(x.findtext('duration'))} for x in frames]
 k=sorted({x.text.strip() for x in r.findall('.//lines/string') if x.text and x.text.strip()});keys.update(k)
 npcs.append({'file':str(f.relative_to(c)),'screen':int(screen) if screen else None,'clips':clips,'keys':k,'trigger':{x.tag:x.text for x in r.findall('trigger_box/*')}})
out['npcs']=npcs;out['translation_keys']=sorted(keys)
out['localization_candidates']=[str(f.relative_to(c.parent)) for f in c.parent.rglob('*') if f.is_file() and (f.suffix.lower() in ('.resx','.resources','.json','.csv','.po','.mo') or 'localiz' in f.name.lower() or 'translation' in f.name.lower() or f.name.lower().endswith('.resources.dll'))]
out['other_content']={k:sorted(str(f.relative_to(c)) for f in (c/k).rglob('*') if f.is_file()) for k in ('ending','props/worlditems','props/hidden wall props','props/achievements')}
pack=a.data/'campaign-4.pack'
if pack.exists():
 with pack.open('rb') as f:head=f.read(16+7*68)
 if head[:4]==b'JKP3':
  out['current_character_clips']={}
  for i,name in enumerate(('idle','walk','charge','rise','fall','recover','touchdown')):
   at=16+i*68;n,loop=struct.unpack_from('<HH',head,at);out['current_character_clips'][name]={'loop':bool(loop),'frames':[dict(zip(('sprite','ticks'),struct.unpack_from('<HH',head,at+4+j*4))) for j in range(min(n,16))]}
path=a.data/'audit-content15.json';path.write_text(json.dumps(out,indent=2,ensure_ascii=False));print(path, len(npcs),'NPC/configs,',len(keys),'dialogue keys')
