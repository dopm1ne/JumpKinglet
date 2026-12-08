#!/usr/bin/env python3
"""Read local PC reference captures; report original draw/animation parameters."""
import argparse, collections, hashlib, json, pathlib, re, zipfile

def records(z, member):
    with z.open(member) as f:
        for line in f:
            try:
                r=json.loads(line)
            except (ValueError,UnicodeError):
                continue
            if isinstance(r,dict):yield r
def obj(x):return x if isinstance(x,dict) else {}
def name(x):
    if isinstance(x,dict):return str(x.get("name") or x.get("Name") or x.get("type") or "")
    return str(x or "")
def vec(x):
    d=obj(x);return [d.get("X"),d.get("Y")]
def digest(p):
    h=hashlib.sha256()
    with p.open("rb") as f:
        for b in iter(lambda:f.read(1024*1024),b""):h.update(b)
    return h.hexdigest()
def method_audit(z):
    index=[];selected=[]
    for r in records(z,"full_il.jsonl"):
        t,n=name(r.get("type")),name(r.get("name"))
        if not t or not n:continue
        k=t+"::"+n
        if re.search(r"king|sprite|animat|camera|gametime|render|draw",k,re.I):
            index.append([t,n,name(r.get("signature"))])
        # Inspect the actual normal player drawing and animation state methods,
        # not just a cutoff in the ending trace.
        tlo=t.lower();nlo=n.lower()
        if re.search(r"multiending|workshop|achievement|language|menu|title|intro|credits",tlo):continue
        core=bool(re.search(r"(?:^|[.+])(?:king|kingentity|kingactor|bodycomp|sprite|spritebatch|camera|jumpgame|gameloop|animation|animator|animationplayer|spriteanimation)(?:$|[.+\x60])",tlo))
        state=bool(re.search(r"player|king|bodycomp|sprite|animation|jumpstate|fallstate|airborne|flystate|failstate|walkstate|chargestate|recoverstate|idle",tlo))
        interesting=bool(re.search(r"draw|render|sprite|animat|position|offset|pivot|center|origin|frame|update|tick|time|speed|init|state|enter|exit|launch|jump|fall|round|transform|hitbox|\\.ctor|\\.cctor",nlo))
        if not ((core or state) and interesting):continue
        refs=[];constants=[];operations=collections.Counter()
        for i in r.get("instructions",[]):
            if not isinstance(i,dict):continue
            op=name(i.get("op",i.get("opcode")));v=i.get("value");off=i.get("offset")
            operations[op]+=1
            if op.startswith(("call","newobj","ldfld","ldsfld","stfld","stsfld","ldftn")) and isinstance(v,str):
                refs.append([off,op,v[:240]])
            elif op.startswith("ldc.") or op.startswith("conv.") or op in ("add","sub","mul","div","div.un","rem","neg"):
                constants.append([off,op,v if isinstance(v,(int,float)) else str(v)[:80]])
        selected.append({"type":t,"name":n,"signature":name(r.get("signature")),"references":refs,"numeric_operations":constants,"opcode_counts":operations})
    return {"index":index,"selected":selected}
def scan(z, member, max_samples=8000):
    out={"member":member,"records":0,"king_texture":0,"normal_actor_matches":0,"samples":[],"source_rects":collections.Counter(),"actor_types":collections.Counter()}
    actor={};last=None
    for r in records(z,member):
        out["records"]+=1
        frame=r.get("frame",r.get("draw"))
        if frame!=last:actor={};last=frame
        event=name(r.get("event"));typ=name(r.get("type"));method=name(r.get("method"))
        if event=="actor_draw":actor=r
        sprite=obj(r.get("sprite"))
        texture=name(sprite.get("texture")) or name(r.get("texture_name")) or name(r.get("texture"))
        tx=texture.lower().replace("\\","/")
        base=bool(re.search(r"(?:^|/)king/base(?:$|[. /])",tx))
        if not base and not ("king" in (typ+" "+method).lower() and event=="actor_draw"):continue
        owner=name(actor.get("type")) or typ
        if base:out["king_texture"]+=1
        out["actor_types"][owner]+=1
        # Preserve all candidate matches; do not infer normal gameplay just
        # from a texture shared by NPCs and ending actors.
        normal=bool(re.search(r"(?:^|[.+])(?:King|KingEntity|KingActor|Player|PlayerEntity)(?:$|[.+])",owner,re.I)) and not re.search(r"ending|babe|npc",owner,re.I)
        if normal:out["normal_actor_matches"]+=1
        src=obj(sprite.get("source"))
        rect=[src.get(k) for k in ("X","Y","Width","Height")]
        if base:out["source_rects"][str(rect)]+=1
        if len(out["samples"])>=max_samples and not normal:continue
        if len(out["samples"])>=2*max_samples:continue
        args=r.get("args");args=args if isinstance(args,list) else []
        out["samples"].append({"frame":frame,"draw":r.get("draw"),"event":event,"phase":r.get("phase") or actor.get("phase"),"owner":owner,"normal_candidate":normal,"type":typ,"method":method,"texture":texture,"source":rect,"pivot":vec(sprite.get("center")),"actor_position":vec(actor.get("position") or obj(actor.get("fields")).get("Position")),"vectors":[vec(v) for v in args if isinstance(v,dict) and "X" in v and "Y" in v],"elapsed_ms":r.get("elapsed_ms")})
    return out
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("reference_dir",type=pathlib.Path);p.add_argument("output",type=pathlib.Path)
    a=p.parse_args()
    archives=sorted(a.reference_dir.rglob("JumpKing-Dynamic*.zip"),key=lambda p:p.stat().st_mtime,reverse=True)
    if not archives:p.error("No JumpKing-Dynamic capture archives found")
    report={"captures":[],"methods":None,"note":"Numeric and symbolic metadata only. Candidate sprite owners need verification; frame counts are not assumed to equal Hz."}
    # The latest capture has full_il; scan earlier references too, including
    # those from the original walk-cycle measurements. Skip duplicate digests.
    seen=set()
    for path in archives[:12]:
        try:
            with zipfile.ZipFile(path) as z:
                names=z.namelist()
                entry={"name":path.name,"members":[n for n in names if n.endswith((".json",".jsonl",".csv"))],"draw_reports":[]}
                if report["methods"] is None and "full_il.jsonl" in names:
                    entry["sha256"]=digest(path);report["methods"]=method_audit(z);report["methods"]["capture"]=path.name
                for member in names:
                    if not member.endswith(".jsonl") or not re.search(r"(?:detail_frames|draw|render|animation|sprite|frames)",member,re.I):continue
                    if "full_il" in member:continue
                    info=z.getinfo(member)
                    if info.file_size>600_000_000:continue
                    key=(info.CRC,info.file_size)
                    if key in seen:continue
                    seen.add(key)
                    row=scan(z,member);entry["draw_reports"].append(row)
                report["captures"].append(entry)
                print(path.name,[(r["member"],r["king_texture"],r["normal_actor_matches"]) for r in entry["draw_reports"]],flush=True)
        except (OSError,zipfile.BadZipFile,RuntimeError) as e:
            report["captures"].append({"name":path.name,"error":str(e)})
    with a.output.open("x",encoding="utf-8") as f:json.dump(report,f,ensure_ascii=False,separators=(",",":"))
    print("REPORTS="+str(a.output))
if __name__=="__main__":main()
