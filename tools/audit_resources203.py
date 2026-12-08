#!/usr/bin/env python3
"""Classify the inventory by subsystem and campaign candidate; not a proof of runtime usage."""
import argparse, json, re, collections
from pathlib import Path

def classify(path):
    p=path.lower(); leaf=p.rsplit('/',1)[-1]; stem=leaf.rsplit('.',1)[0]; screen=None
    if p.startswith('content/screens/'):
        parts=p.split('/'); group=parts[2]; subsystem={'background':'background','midground':'platform artwork','foreground':'foreground','masks':'weather masks','scrolling':'parallax'}.get(group,'screen configuration')
        m=re.search(r'(\d+)$',stem)
        if m and (group in ('background','midground','foreground','masks') or stem.startswith('scroll') and leaf.endswith('.xml')):screen=int(m[1])
        return subsystem,screen,'Imported by existing pipelines; composition/timing still needs comparison' if screen and screen<=43 else 'Shared, unresolved or outside Main Babe; check XML references'
    if p.startswith('content/gui/'):
        if stem in ('cursor','frame'):return 'GUI',None,'0.20.3 local importer'
        if stem=='location_settings':return 'GUI / location',None,'Current location metadata; audio still pending'
        if stem=='earthquake_settings':return 'screen effects',None,'Pending earthquake integration'
        return 'GUI',None,'Candidate for original control widgets/loading; not required merely because present'
    if p.startswith('content/king/'):
        if stem=='base':return 'player poses',None,'Partially mapped; exact original timing pending Reference Lab'
        if stem=='shoes':return 'player equipment',None,'13 overlays implemented; verify'
        if any(x in stem for x in ('_owl','_nbp')) or stem in ('cape_owl','gnomehat'):return 'player equipment',None,'Expansion candidate; verify scope'
        return 'player equipment',None,'Match item/skin rules and source rectangles before importing'
    if p.startswith('content/ending/') or p.startswith('content/audio/babe/'):
        return 'ending',None,'Expansion candidate' if 'nbp_' in stem or 'owl_' in stem else 'Pending sequence; verify actual campaign usage'
    if p.startswith('content/props/messages/'):
        m=re.match(r'(\d+)_',stem);screen=int(m[1]) if m else None
        return 'world messages',screen,'Pending in Main Babe' if screen and screen<=43 else 'Outside scope or unresolved'
    if p.startswith('content/props/hidden_walls/'):
        m=re.match(r'hidden_wall(\d+)$',stem);screen=int(m[1]) if m and leaf.endswith('.xml') else None
        return 'hidden walls',screen,'Main Babe partial; verify actual trigger and layers' if screen and screen<=43 else 'Shared, outside scope or unresolved'
    if p.startswith('content/props/achievements/'):return 'achievements',None,'Pending; determine eligibility by Main Babe'
    if p.startswith('content/props/worlditems/'):return 'inventory / world items',None,'Cap and Gold Ring partial; use worlditems.xml to resolve campaign and triggers'
    if p.startswith('content/props/'):return 'NPC / environment / events',None,'Match XML by screen and referenced texture; partial runtime integration'
    if p.startswith('content/particles/'):return 'particles / weather',None,'Main Babe rain and snow imported; validate other emitters by source references'
    if p.startswith('content/audio/gui_sfx/'):
        return 'GUI audio',None,'0.20.3 local importer' if stem in ('menu_open','selecta','menu_confirm') else 'Pending event-specific playback'
    if p.startswith('content/audio/jump_king/'):return 'movement / terrain audio',None,'Base SFX implemented; verify material variants and triggers'
    if p.startswith('content/audio/'):
        return 'music / ambience / event audio',None,'Verify scene/event mapping; menu and zone music partial'
    if p.startswith('content/font/'):return 'fonts',None,'Four original SpriteFonts in UI; remaining are candidates, not necessarily required'
    if p.startswith('content/saves'):return 'original save data',None,'Do not import or redistribute'
    if p.startswith('content/shaders/'):return 'rendering effects',None,'Inspect original effect semantics; PSP requires native equivalent'
    if stem in ('level','slopes'):return 'collision / slopes',None,'Terrain partial; 25 ambiguous cells remain'
    if stem in ('title_logo','jk_nexile_logo'):return 'title / splash',None,'Title imported; splash/intro sequence pending verification'
    if p.startswith('content/'):return 'other content',None,'Unresolved; investigate references'
    return 'original runtime / metadata',None,'Not a PSP asset; keep local, do not redistribute'

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--inventory',type=Path,default=Path('assets/generated/local-inventory.json'));p.add_argument('--output',type=Path,required=True);a=p.parse_args();rows=[]
    for f in json.loads(a.inventory.read_text())['files']:
        path=f['path']; subsystem,screen,status=classify(path);rows.append(dict(path=path,subsystem=subsystem,screen_candidate=screen,disposition=status))
    a.output.write_text(json.dumps(dict(count=len(rows),categories=dict(collections.Counter(r['subsystem'] for r in rows)),files=rows),indent=2)+'\n');print('Classified',len(rows),'inventory entries; runtime usage is not inferred from filenames alone.')
if __name__=='__main__':main()
