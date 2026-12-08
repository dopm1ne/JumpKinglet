#!/usr/bin/env python3
"""Inspect private local ending traces; export bounded metadata, never raw assets or IL."""
import argparse
import collections
import hashlib
import json
import pathlib
import re
import zipfile

ENDING = re.compile(r'ending|endgame|victory|credits?|cherub|gargoyle|cutscene|summit|epilogue|flight|babe', re.I)
IDENTITY = re.compile(r'^[A-Za-z0-9_./\\:+ -]{1,180}$')
IDENTITY_KEYS = re.compile(r'^(phase|case|name|type|kind|event|method|asset|texture|sprite|animation|layer|resource|path|source|state|class|node|target|tag|key|id|screen|stage|sound|music|file|content|function)(?:_?(?:name|id|key|path|type))?$', re.I)
BLOCK_KEYS = re.compile(r'^(text|lines?|dialogue|message|description|il|instructions|bytes|pixels|data|payload|stack|sourcecode)$', re.I)
FILES = ('runtime/detail_frames.jsonl', 'runtime/runtime_events.jsonl',
         'runtime/physics_ticks.jsonl')
MAX_PHASES = 150
MAX_SAMPLES = 64
MAX_SAMPLE_BYTES = 32000

def identity(value):
    return isinstance(value, str) and IDENTITY.fullmatch(value) is not None

def sanitize(value, key='', depth=0):
    if depth >= 9 or BLOCK_KEYS.fullmatch(key):
        return None
    if value is None or isinstance(value, (bool, int, float)):
        return value
    if isinstance(value, str):
        return value if IDENTITY_KEYS.fullmatch(key) and identity(value) else None
    if isinstance(value, dict):
        out = {}
        for k, v in list(value.items())[:120]:
            if not isinstance(k, str) or not identity(k):
                continue
            item = sanitize(v, k, depth + 1)
            if item is not None:
                out[k] = item
        return out
    if isinstance(value, list):
        return [v for x in value[:64] if (v := sanitize(x, key, depth + 1)) is not None]
    return None

def bounded(obj):
    clean = sanitize(obj)
    if len(json.dumps(clean, ensure_ascii=True)) <= MAX_SAMPLE_BYTES:
        return clean
    if isinstance(clean, dict):
        out = {}
        for k,v in clean.items():
            trial = dict(out, **{k:v})
            if len(json.dumps(trial, ensure_ascii=True)) <= MAX_SAMPLE_BYTES:
                out[k] = v
        out['_sample_truncated'] = True
        return out
    return {'_sample_truncated': True}

def labels(obj, depth=0):
    if depth >= 3 or not isinstance(obj, dict):
        return []
    result = []
    for k,v in obj.items():
        if isinstance(v, str) and IDENTITY_KEYS.fullmatch(k) and identity(v):
            result.append(v)
        elif isinstance(v, dict):
            result.extend(labels(v, depth + 1))
    return result

def collect_fields(obj, fields, resources, path='', depth=0):
    if depth >= 9:
        return
    if isinstance(obj, dict):
        for k,v in list(obj.items())[:120]:
            if not isinstance(k,str) or not identity(k) or BLOCK_KEYS.fullmatch(k):
                continue
            p = path + '.' + k if path else k
            if len(fields) < 3000 or p in fields:
                fields[p] += 1
            if identity(v) and IDENTITY_KEYS.fullmatch(k):
                if len(resources) < 2000 or v in resources:
                    resources[v] += 1
            if isinstance(v,(dict,list)):
                collect_fields(v, fields, resources, p, depth+1)
    elif isinstance(obj,list):
        for v in obj[:64]:
            collect_fields(v, fields, resources, path+'[]', depth+1)

def scan(archive, member):
    phases = collections.Counter()
    fields, resources = collections.Counter(), collections.Counter()
    samples, initial = [], []
    selected = total = invalid = 0
    first = last = None
    with archive.open(member) as stream:
        for raw in stream:
            total += 1
            try:
                row = json.loads(raw)
            except (ValueError, UnicodeError):
                invalid += 1
                continue
            if not isinstance(row, dict):
                continue
            if len(initial) < 2:
                initial.append(bounded(row))
            phase = row.get('phase', row.get('case', 'unlabelled'))
            if not identity(phase):
                phase = 'unlabelled'
            if len(phases) < MAX_PHASES or phase in phases:
                phases[phase] += 1
            else:
                phases['[other]'] += 1
            if not ENDING.search(' '.join(labels(row))):
                continue
            selected += 1
            tick = next((row.get(k) for k in ('tick','frame','update','frame_index','index')
                         if isinstance(row.get(k),int)),None)
            if tick is not None:
                first = tick if first is None else min(first,tick)
                last = tick if last is None else max(last,tick)
            collect_fields(row, fields, resources)
            entry = {'line':total,'tick':tick,'record':bounded(row)}
            # Deterministic reservoir with logarithmic checkpoints and bounded
            # storage: retain first 16, then a uniformly thinned later sample.
            if selected <= 16:
                samples.append(entry)
            elif selected <= MAX_SAMPLES:
                samples.append(entry)
            elif selected % 97 == 0:
                samples[16 + ((selected // 97) % (MAX_SAMPLES-16))] = entry
    return {'records':total,'invalid_json':invalid,'ending_matches':selected,
            'min_tick':first,'max_tick':last,'phase_counts':phases,
            'field_counts':fields,'identifier_counts':resources,
            'schema_samples':initial,'ending_samples':sorted(samples,key=lambda s:s['line'])}

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('capture',type=pathlib.Path)
    p.add_argument('output',type=pathlib.Path)
    args=p.parse_args()
    sha=hashlib.sha256()
    with args.capture.open('rb') as f:
        for block in iter(lambda:f.read(1024*1024),b''):
            sha.update(block)
    summary={'capture_sha256':sha.hexdigest(),'format':1,
             'scope':'bounded identifier and numeric metadata; no raw assets or IL',
             'members':{},'missing':[]}
    with zipfile.ZipFile(args.capture) as src:
        names=set(src.namelist())
        with zipfile.ZipFile(args.output,'x',compression=zipfile.ZIP_DEFLATED) as out:
            for member in FILES:
                if member not in names:
                    summary['missing'].append(member)
                    continue
                result=scan(src,member)
                summary['members'][member]={k:result[k] for k in
                    ('records','invalid_json','ending_matches','min_tick','max_tick')}
                out.writestr(pathlib.PurePosixPath(member).stem+'.json',
                             json.dumps(result,ensure_ascii=True,indent=2))
                print(member,summary['members'][member],flush=True)
            summary['status']='observed' if any(v['ending_matches'] for v in summary['members'].values()) else 'no_matching_records'
            out.writestr('summary.json',json.dumps(summary,indent=2))
    print('REPORTS='+str(args.output),flush=True)
    return 0 if summary['status']=='observed' else 1

if __name__=='__main__':
    raise SystemExit(main())
