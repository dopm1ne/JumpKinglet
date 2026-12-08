#!/usr/bin/env python3
"""Targeted local ending credit/audio evidence. No binaries or texture payloads exported."""
import argparse, collections, hashlib, json, pathlib, re, zipfile
FIRST=42209
LAST=47547
EXPECTED="927a3a23666252add45db6200aa8dac8142e10ba10acdc1090e87b0043a571eb"
TARGET=re.compile(r"MultiEnding\.|FadeTextEntity|SpawnTextNode|BTPlayMusic|LanguageManager|JKContentManager.*(?:Music|Audio)|(?:^|\.)OneShotSound$")
LIMIT=256
def sha(path):
    h=hashlib.sha256()
    with path.open("rb") as f:
        for b in iter(lambda:f.read(1024*1024),b""):h.update(b)
    return h.hexdigest()
def walk(v,depth=0):
    if depth>5:return None
    if isinstance(v,(int,float,bool)) or v is None:return v
    if isinstance(v,str):return v[:LIMIT] if len(v)<=LIMIT else None
    if isinstance(v,list):return [walk(x,depth+1) for x in v[:64]]
    if isinstance(v,dict):
        return {k:walk(x,depth+1) for k,x in v.items() if isinstance(k,str) and not re.search(r"base64|raw_il|pixels|buffer|payload|bytes",k,re.I)}
    return None
def read(z,name):
    with z.open(name) as f:
        for line in f:
            r=json.loads(line)
            if isinstance(r,dict):yield r
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("capture",type=pathlib.Path)
    p.add_argument("output",type=pathlib.Path)
    a=p.parse_args()
    if sha(a.capture)!=EXPECTED:p.error("Unexpected reference archive")
    result={"capture_sha256":EXPECTED,"first_frame":FIRST,"last_frame":LAST,
            "methods":[],"events":[],"text_draw_samples":[],"text_draw_counts":{},"schema":{}}
    counts=collections.Counter()
    with zipfile.ZipFile(a.capture) as z:
        for r in read(z,"full_il.jsonl"):
            t,n=r.get("type",""),r.get("name","")
            if not isinstance(t,str) or not isinstance(n,str) or not TARGET.search(t):continue
            if t.endswith("LanguageManager") and n not in (".cctor","get_FULL_CREDITS","get_CREDITS_ROLL"):continue
            if "LanguageManager+" in t and not t.endswith("+Credit"):continue
            if "JKContentManager" in t and n not in (".ctor",".cctor","Load","LoadContent"):continue
            # Keep only literals, reference identifiers and opcode offsets; no raw method bytes.
            ins=[]
            for x in r.get("instructions",[]):
                if not isinstance(x,dict):continue
                op=x.get("op",x.get("opcode",""))
                if not isinstance(op,str):continue
                if op.startswith(("ldc.","ldstr","ldfld","ldsfld","stfld","stsfld","call","newobj","newarr","ldelem","stelem","br","ldloc","stloc")):
                    ins.append(walk(x))
            result["methods"].append({"type":t,"name":n,"instructions":ins})
        for r in read(z,"runtime/runtime_events.jsonl"):
            t=r.get("frame")
            if not isinstance(t,int) or not FIRST-3<=t<=LAST+2:continue
            m=str(r.get("method",""))
            if re.search(r"Sound|Music|Ending|Fade|Text|Credit|AddItem",m,re.I):
                result["events"].append({"tick":t-FIRST+3,"record":walk(r)})
        seen=set()
        for r in read(z,"runtime/detail_frames.jsonl"):
            t=r.get("frame")
            if not isinstance(t,int) or not FIRST<=t<=LAST:continue
            # Trace may not instrument text draws. Record that absence rather than infer them.
            labels=" ".join(str(r.get(k,"")) for k in ("event","type","method","texture_name"))
            if not re.search(r"FadeText|SpawnText|DrawString|Credit|SpriteFont|text_draw",labels,re.I):continue
            counts[labels[:LIMIT]]+=1
            key=(labels,t//60)
            if key not in seen and len(result["text_draw_samples"])<240:
                seen.add(key)
                result["text_draw_samples"].append({"tick":t-FIRST+3,"record":walk(r)})
    result["text_draw_counts"]=dict(counts)
    result["schema"]={"methods":len(result["methods"]),"events":len(result["events"]),"text_samples":len(result["text_draw_samples"])}
    with a.output.open("x",encoding="utf-8") as f:json.dump(result,f,ensure_ascii=False,indent=2)
    print("REPORTS="+str(a.output));print(json.dumps(result["schema"]))
if __name__=="__main__":main()
