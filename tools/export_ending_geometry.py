#!/usr/bin/env python3
"""Export ordered draw geometry and event metadata within the observed normal ending."""
import argparse
import collections
import csv
import hashlib
import io
import json
import pathlib
import re
import zipfile

FIRST=42209
LAST=47546
EXPECTED_SHA='927a3a23666252add45db6200aa8dac8142e10ba10acdc1090e87b0043a571eb'
SAFE=re.compile(r'^[A-Za-z0-9_./\\:+ -]{1,240}$')
def label(x):
    return x if isinstance(x,str) and SAFE.fullmatch(x) else ''
def obj(x):
    return x if isinstance(x,dict) else {}
def num(x):
    return x if isinstance(x,(int,float)) and not isinstance(x,bool) else ''
def vec(x):
    x=obj(x)
    return [num(x.get('X')),num(x.get('Y'))]
def rect(x):
    x=obj(x)
    return [num(x.get(k)) for k in ('X','Y','Width','Height')]
def sha256(p):
    h=hashlib.sha256()
    with p.open('rb') as f:
        for b in iter(lambda:f.read(1024*1024),b''):
            h.update(b)
    return h.hexdigest()

def rows(src,member,lo,hi,stats):
    with src.open(member) as f:
        for raw in f:
            stats['scanned']+=1
            try:
                r=json.loads(raw)
            except (ValueError,UnicodeError):
                stats['invalid_json']+=1
                continue
            if not isinstance(r,dict):
                continue
            t=r.get('frame')
            if isinstance(t,int) and lo<=t<=hi:
                stats['selected']+=1
                yield r

def draw_data(r):
    sprite=obj(r.get('sprite'))
    fields=obj(r.get('fields'))
    texture=sprite.get('texture')
    if isinstance(texture,dict):
        texture=texture.get('name') or texture.get('Name') or texture.get('type')
    args=r.get('args')
    if not isinstance(args,list): args=[]
    # Preserve vector argument order; do not assume world vs screen coordinates.
    vectors=[vec(a) for a in args if isinstance(a,dict) and 'X' in a and 'Y' in a]
    position=r.get('position') or fields.get('Position')
    return [r['frame'],r['frame']-FIRST+3,num(r.get('draw')),label(r.get('event')),
            label(r.get('type')),label(r.get('method')),label(r.get('texture_name')),
            label(texture),label(sprite.get('type')),*rect(sprite.get('source')),
            *vec(sprite.get('center')),*vec(position),
            json.dumps(vectors,separators=(',',':')),num(r.get('elapsed_ms'))]

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('capture',type=pathlib.Path)
    p.add_argument('output',type=pathlib.Path)
    a=p.parse_args()
    sha=sha256(a.capture)
    if sha!=EXPECTED_SHA:
        p.error('Capture differs from the observed 0130 reference; frame window not applicable.')
    result={'capture_sha256':sha,'first_frame':FIRST,'last_frame':LAST,
            'coordinate_note':'Original numeric values only. Tick column uses first observed draw + 3, not proven cutscene start.',
            'members':{}}
    with zipfile.ZipFile(a.capture) as src,zipfile.ZipFile(a.output,'x',compression=zipfile.ZIP_DEFLATED,compresslevel=6) as out:
        stats=collections.Counter()
        events=collections.Counter()
        textures=collections.Counter()
        types=collections.Counter()
        frames=set()
        with out.open('draw_geometry.csv','w') as raw,io.TextIOWrapper(raw,encoding='utf-8',newline='') as f:
            w=csv.writer(f)
            w.writerow(['frame','relative_tick_estimate','draw','event','actor_type','method','texture_name','sprite_texture','sprite_type','src_x','src_y','src_w','src_h','pivot_x','pivot_y','pos_x','pos_y','vector_args','elapsed_ms'])
            for r in rows(src,'runtime/detail_frames.jsonl',FIRST,LAST,stats):
                row=draw_data(r)
                events[row[3]]+=1
                types[row[4]]+=1
                frames.add(row[0])
                if row[6] or row[7]: textures[row[6] or row[7]]+=1
                # Include every record in the time window, including generic draw calls.
                w.writerow(row)
        result['members']['detail_frames']={**stats,'event_counts':events,'actor_type_counts':types,'texture_counts':textures,'distinct_frames':len(frames)}
        stats=collections.Counter()
        methods=collections.Counter()
        with out.open('events.csv','w') as raw,io.TextIOWrapper(raw,encoding='utf-8',newline='') as f:
            w=csv.writer(f)
            w.writerow(['frame','event','phase','method','count','body_tick','elapsed_ms','arg_vectors','numeric_args','field_type'])
            for r in rows(src,'runtime/runtime_events.jsonl',FIRST-30,LAST+30,stats):
                args=r.get('args')
                if not isinstance(args,list):args=[]
                vectors=[vec(x) for x in args if isinstance(x,dict) and 'X' in x and 'Y' in x]
                numbers=[x for x in args if isinstance(x,(int,float,bool))]
                method=label(r.get('method'))
                if method:methods[method]+=1
                w.writerow([r['frame'],label(r.get('event')),label(r.get('phase')),method,num(r.get('count')),num(r.get('body_tick')),num(r.get('elapsed_ms')),json.dumps(vectors),json.dumps(numbers),label(obj(r.get('fields')).get('type'))])
        result['members']['runtime_events']={**stats,'methods':methods}
        result['status']='observed' if frames else 'blocked_no_frames'
        out.writestr('summary.json',json.dumps(result,indent=2,ensure_ascii=True))
    print('REPORTS='+str(a.output))
    print('Frames:',len(frames),'Textures:',len(textures))
    return 0 if frames else 1

if __name__=='__main__':
    raise SystemExit(main())
