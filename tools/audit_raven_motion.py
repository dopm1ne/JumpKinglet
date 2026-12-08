#!/usr/bin/env python3
"""Extract original raven and King presentation evidence; never modify the game."""
import argparse, collections, csv, hashlib, io, json, pathlib, re, struct, zipfile
def obj(x):return x if isinstance(x,dict) else {}
def vec(x):
    d=obj(x);return [d.get("X"),d.get("Y")]
def rect(x):
    d=obj(x);return [d.get(k) for k in ("X","Y","Width","Height")]
def name(x):
    if isinstance(x,dict):return x.get("name") or x.get("Name") or x.get("type") or ""
    return str(x or "")
def sha(p):
    h=hashlib.sha256()
    with p.open("rb") as f:
        for b in iter(lambda:f.read(1024*1024),b""):h.update(b)
    return h.hexdigest()
def perches(data):
    result={}
    if data is None:return result
    for n in ("dialogue201.bin","dialogue20.bin"):
        p=data/n
        if not p.is_file():continue
        raw=p.read_bytes()
        if len(raw)!=251456 or raw[163840:163844]!=b"JD20":continue
        offset=163840+12+4*130
        u,v=struct.unpack_from("<2H",raw,offset)
        result[n]={"sha256":sha(p),"atlas_uv":[u,v],"perches":[dict(zip(("screen","x","y","treasure","look_left","fly_left"),struct.unpack_from("<6H",raw,offset+4+12*i))) for i in range(14)]}
    p=data/"campaign-4.pack"
    if p.is_file():
        with p.open("rb") as f:raw=f.read(16+7*68+3*4096*2+256*256*4+64*12)
        if raw[:4]==b"JKP3":
            clips={}
            for i,n in enumerate(("idle","walk","charge","rise","fall","recover","touchdown")):
                count,loop=struct.unpack_from("<2H",raw,16+i*68)
                if 1<=count<=16:clips[n]={"loop":loop,"frames":[struct.unpack_from("<2H",raw,20+i*68+4*j) for j in range(count)]}
            off=16+7*68+3*4096*2+256*256*4
            result["king_pack"]={"clips":clips,"sprites":[[i,*struct.unpack_from("<6H",raw,off+12*i)] for i in range(64) if struct.unpack_from("<6H",raw,off+12*i)[2]]}
    return result
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("capture",type=pathlib.Path)
    p.add_argument("output",type=pathlib.Path)
    p.add_argument("--data",type=pathlib.Path)
    a=p.parse_args()
    report={"capture_sha256":sha(a.capture),"local":perches(a.data),"draw_counts":collections.Counter(),"phase_counts":collections.Counter(),"actor_types":collections.Counter(),"samples":{},"note":"Draw argument vectors are preserved; screen/world meaning and normalized pivot must be verified. No timing inference from omitted draws."}
    with zipfile.ZipFile(a.capture) as z,zipfile.ZipFile(a.output,"x",compression=zipfile.ZIP_DEFLATED) as out:
        with out.open("presentation.csv","w") as raw,io.TextIOWrapper(raw,encoding="utf-8",newline="") as f:
            w=csv.writer(f);w.writerow(["frame","draw","phase","event","actor_type","method","texture","source_x","source_y","source_w","source_h","pivot_x","pivot_y","pos_x","pos_y","vector_args","elapsed_ms","actor_pos_x","actor_pos_y"])
            actor={};actor_frame=None
            for line in z.open("runtime/detail_frames.jsonl"):
                r=json.loads(line);frame=r.get("frame")
                if frame!=actor_frame:actor={};actor_frame=frame
                event=r.get("event","");typ=name(r.get("type"));method=name(r.get("method"))
                if event=="actor_draw":actor=r
                sprite=obj(r.get("sprite"));texture=name(r.get("texture_name")) or name(sprite.get("texture"))
                key=(texture+" "+typ+" "+method).lower().replace("\\","/")
                group="raven" if "raven" in key else "king" if re.search(r"(?:^|/)king/base(?:\b|$)|\bking\.draw\b|kingactor",key) else ""
                if not group:continue
                if isinstance(frame,int) and frame>=42209 and group=="king":continue
                if event not in ("sprite_draw","actor_draw"):continue
                fields=obj(r.get("fields"));pos=r.get("position") or fields.get("Position")
                actorpos=actor.get("position") or obj(actor.get("fields")).get("Position")
                args=r.get("args");args=args if isinstance(args,list) else []
                vectors=[vec(v) for v in args if isinstance(v,dict) and "X" in v and "Y" in v]
                phase=r.get("phase") or actor.get("phase") or ""
                row=[frame,r.get("draw"),phase,event,typ,method,texture,*rect(sprite.get("source")),*vec(sprite.get("center")),*vec(pos),json.dumps(vectors,separators=(",",":")),r.get("elapsed_ms"),*vec(actorpos)]
                w.writerow(row)
                report["draw_counts"][group+"_"+event]+=1
                report["phase_counts"][str(phase)]+=1
                report["actor_types"][name(actor.get("type"))]+=1
                k=group+"_"+event
                samples=report["samples"].setdefault(k,[])
                if len(samples)<12:samples.append(row)
        with out.open("motion.csv","w") as raw,io.TextIOWrapper(raw,encoding="utf-8",newline="") as f:
            w=csv.writer(f);w.writerow(["phase","frame","tick","keys","before_x","before_y","after_x","after_y","vx","vy","ground","knocked"])
            for line in z.open("runtime/physics_ticks.jsonl"):
                r=json.loads(line);b=obj(r.get("before"));a2=obj(r.get("after"))
                if not b or not a2:continue
                w.writerow([r.get("phase"),r.get("frame"),r.get("tick"),json.dumps(r.get("keys")), *vec(b.get("position")), *vec(a2.get("position")), *vec(a2.get("velocity")),a2.get("ground"),a2.get("knocked")])
        out.writestr("summary.json",json.dumps(report,indent=2))
    print("REPORTS="+str(a.output))
    print(json.dumps(report["draw_counts"]))
if __name__=="__main__":main()
