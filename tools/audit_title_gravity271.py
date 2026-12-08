#!/usr/bin/env python3
"""Read title timing and gravity metadata from a private PC capture."""
import argparse, collections, hashlib, json, math, pathlib, re, zipfile

TITLE = re.compile(r"JumpKing\.GameManager\.TitleScreen\.(?:LogoEntity|MoveUp|Shake|PlayLogo|FadeLogo|LogoWaitUntilStart|PressStartEntity)(?:$|\+)")
GRAVITY = re.compile(r"JumpKing\.(?:PlayerValues(?:\+.*)?|BodyCompBehaviours\.ApplyGravityBehaviour|Player\.JumpState|BlockBehaviours\.(?:IceBlockBehaviour|SnowBlockBehaviour))$")
def sha(p):
    h=hashlib.sha256()
    with p.open("rb") as f:
        for b in iter(lambda:f.read(1024*1024),b""):h.update(b)
    return h.hexdigest()
def records(z,n):
    with z.open(n) as f:
        for line in f:
            try:r=json.loads(line)
            except (ValueError,UnicodeError):continue
            if isinstance(r,dict):yield r
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("capture",type=pathlib.Path);p.add_argument("output",type=pathlib.Path)
    a=p.parse_args()
    report={"capture_sha256":sha(a.capture),"title_methods":[],"gravity_methods":[],"title_events":{},"gravity_delta_counts":{},"note":"Metadata only; no executable, assets or raw IL bytes. Title observations may be absent if the title was not instrumented."}
    with zipfile.ZipFile(a.capture) as z:
        for r in records(z,"full_il.jsonl"):
            t=str(r.get("type",""));n=str(r.get("name",""))
            group="title_methods" if TITLE.match(t) else "gravity_methods" if GRAVITY.match(t) and re.search(r"gravity|fps|jump|fall|factor|strength|ExecuteBehaviour|ModifyGravity|\.cctor",n,re.I) else None
            if group is None:continue
            # Preserve instruction order, numerical operands and call/field identifiers.
            ops=[]
            for ins in r.get("instructions",[]):
                if not isinstance(ins,dict):continue
                op=str(ins.get("op",ins.get("opcode","")));v=ins.get("value")
                if op=="ldstr":v=None
                if not isinstance(v,(str,int,float,bool,type(None))):v=str(v)[:200]
                ops.append([ins.get("offset"),op,v])
            report[group].append({"type":t,"name":n,"signature":str(r.get("signature","")),"operations":ops})
        for member in ("runtime/runtime_events.jsonl","manual/runtime_events.jsonl","runtime/detail_frames.jsonl","manual/detail_frames.jsonl"):
            if member not in z.namelist():continue
            counts=collections.Counter();samples={}
            for r in records(z,member):
                method=str(r.get("method",""));typ=str(r.get("type",""))
                if not re.search(r"LogoEntity|MoveUp|Shake|PlayLogo|FadeLogo|PressStartEntity|LogoWaitUntilStart|title.?logo",typ+" "+method+" "+str(r.get("texture_name","")),re.I):continue
                key=typ+"::"+method
                counts[key]+=1
                sample=samples.setdefault(key,[])
                if len(sample)<40:
                    sample.append({k:r[k] for k in ("frame","draw","event","type","method","elapsed_ms","position","sprite","args") if k in r})
            report["title_events"][member]={"counts":counts,"samples":samples}
        counts=collections.Counter();last=None
        if "runtime/physics_ticks.jsonl" in z.namelist():
            for r in records(z,"runtime/physics_ticks.jsonl"):
                b=r.get("before",{});after=r.get("after",{})
                if last and r.get("phase")==last.get("phase") and isinstance(r.get("tick"),int) and r["tick"]==last.get("tick",-2)+1:
                    old=last.get("after",{})
                    if not any(x.get("ground") or x.get("knocked") for x in (old,after)):
                        try:counts[str(round(float(after["velocity"]["Y"])-float(old["velocity"]["Y"]),6))]+=1
                        except (KeyError,TypeError,ValueError):pass
                last=r
        report["gravity_delta_counts"]=dict(counts.most_common(24))
    with a.output.open("x",encoding="utf-8") as f:json.dump(report,f,indent=2,ensure_ascii=True)
    print("TITLE_GRAVITY_REPORT="+str(a.output))
    print("title methods:",len(report["title_methods"]),"gravity methods:",len(report["gravity_methods"]))
if __name__=="__main__":main()
