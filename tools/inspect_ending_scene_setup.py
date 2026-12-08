#!/usr/bin/env python3
"""Locate ending scene setup and screen-loader metadata in a local reference archive."""
import argparse, collections, json, pathlib, re, zipfile
TARGET=re.compile(r'MultiEnding|NormalEnding|EndingKing|EndingBabe|EndingCherub|ScreenManager|ScreenRenderer|ScreenLoader|ScreenData|CameraManager|DrawScreens|DrawScreen|LoadScreen|screens[/\\](?:background|midground|foreground)|credits',re.I)
ASSET=re.compile(r'(?:Content[/\\])?(?:screens|ending)[/\\][A-Za-z0-9_./\\ -]{1,150}',re.I)
METHOD=re.compile(r'[A-Za-z_][A-Za-z0-9_.+/\x60<>]{2,180}::[A-Za-z_.$<>][A-Za-z0-9_.$<>\x60]{0,100}')
def strings(obj):
    if isinstance(obj,str): yield obj
    elif isinstance(obj,dict):
        for k,v in obj.items():
            yield k
            yield from strings(v)
    elif isinstance(obj,list):
        for v in obj: yield from strings(v)
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('capture',type=pathlib.Path)
    p.add_argument('output',type=pathlib.Path)
    a=p.parse_args()
    records=[]; matches=0; total=0; errors=0
    methods=collections.Counter(); assets=collections.Counter()
    schemas=collections.Counter()
    with zipfile.ZipFile(a.capture) as z:
        with z.open('full_il.jsonl') as f:
            for line in f:
                total+=1
                try:r=json.loads(line)
                except (ValueError,UnicodeError):
                    errors+=1;continue
                if not isinstance(r,dict):continue
                schemas[','.join(sorted(r))]+=1
                values=list(strings(r))
                if not any(TARGET.search(v) for v in values):continue
                matches+=1
                ms=list(dict.fromkeys(m for v in values for m in METHOD.findall(v)))
                aa=list(dict.fromkeys(m for v in values for m in ASSET.findall(v)))
                methods.update(ms);assets.update(aa)
                # Only identifiers and numeric fields, not method bodies or resource payloads.
                identity={k:v for k,v in r.items() if isinstance(v,str) and len(v)<=240 and
                          re.fullmatch(r'[A-Za-z0-9_ .:/\\+\x60<>-]+',v) and
                          re.search(r'method|name|type|class|declaring|signature',k,re.I)}
                nums={k:v for k,v in r.items() if isinstance(v,(int,float)) and not isinstance(v,bool)}
                if len(records)<1500:
                    records.append({'line':total,'identity':identity,'numeric_fields':nums,
                                    'methods':ms[:120],'asset_paths':aa[:120]})
    result={'records_scanned':total,'matches':matches,'invalid_json':errors,'schemas':schemas,
            'methods':methods,'asset_paths':assets,'matching_record_metadata':records,
            'truncated':matches>len(records)}
    with a.output.open('x',encoding='utf-8') as f:json.dump(result,f,indent=2,ensure_ascii=True)
    print('REPORTS='+str(a.output));print('Matching records:',matches,'asset paths:',len(assets))
    return 0 if matches else 1
if __name__=='__main__':raise SystemExit(main())
