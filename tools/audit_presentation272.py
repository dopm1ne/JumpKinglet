#!/usr/bin/env python3
"""Complete scoped metadata audit from the local PC reference. No assets or binary redistribution."""
import argparse, collections, hashlib, json, pathlib, re, zipfile
GROUPS = {
 "title":r"^JumpKing\.GameManager\.(?:TitleScreen\.|NexileLogoScreen|TitleScreenResult)",
 "intro":r"^JumpKing\.GameManager\.(?:IntroState|FadeTextEntity|GameLoop|LoseGame|SetTitleScreenResultNode|CheckTitleScreenResult)",
 "menu":r"^JumpKing\.(?:PauseMenu\.|Controller\.MenuController|JKContentManager\+Audio\+Menu)",
 "character":r"^JumpKing\.(?:Player\.(?:PlayerEntity|WalkAnim|JumpState|FailState|nodes\.|.*(?:State|Anim)|BodyComp|CameraFollowComp)|PlayerValues|JKContentManager\+PlayerSprites|JKMemory\.(?:KingSpriteLayers\.Regular|IKingSpriteGroup|LayeredKingSprites|ContentUtil))",
 "transitions":r"^JumpKing\.(?:Util\.(?:FadeNode|DrawBT\.|TimerIndex|TextHelper)|MiscEntities\.(?:IFadePopupEntity|DisplayTextEntity)|MiscSystems\.(?:LocationText\.|FadeRoutine|StopFadeRoutine|ScreenShake|Screenshake)|Camera|Game1|JumpGame|Timer|Level\.LevelManager)",
 "ambient":r"^JumpKing\.(?:MiscEntities\.(?:OldMan|Merchant|Raven)|Props\.|Particles\.|Level\.ScrollingBackground|Weather)",
 "ending":r"^JumpKing\.GameManager\.(?:MultiEnding\.NormalEnding|MultiEnding\.GameEnding|EndingPictureScreen|StatsScreen)"
}
def read(z,n):
    with z.open(n) as f:
        for line in f:
            try:r=json.loads(line)
            except (ValueError,UnicodeError):continue
            if isinstance(r,dict):yield r
def digest(p):
    h=hashlib.sha256()
    with p.open("rb") as f:
        for b in iter(lambda:f.read(1024*1024),b""):h.update(b)
    return h.hexdigest()
def groups(t):
    return [k for k,pat in GROUPS.items() if re.search(pat,t)]
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("capture",type=pathlib.Path);p.add_argument("output",type=pathlib.Path)
    a=p.parse_args()
    report={"capture_sha256":digest(a.capture),"method_groups":{k:[] for k in GROUPS},"runtime":{},"note":"Static numeric operands and symbolic call/field references; no raw IL bytes, strings from the game, textures or audio. Method presence alone does not establish execution or exact timing."}
    with zipfile.ZipFile(a.capture) as z:
        for r in read(z,"full_il.jsonl"):
            t=str(r.get("type",""));n=str(r.get("name",""));g=groups(t)
            if not g:continue
            ops=[]
            for i in r.get("instructions",[]):
                if not isinstance(i,dict):continue
                op=str(i.get("op",i.get("opcode","")));v=i.get("value")
                # Keep arithmetic, branch targets, constants and call order.
                if op=="ldstr":v=None
                if not isinstance(v,(str,int,float,bool,type(None))):v=str(v)[:240]
                ops.append([i.get("offset"),op,v])
            row={"type":t,"name":n,"signature":str(r.get("signature","")),"operations":ops}
            for k in g:report["method_groups"][k].append(row)
        for member in z.namelist():
            if not member.endswith(("runtime_events.jsonl","detail_frames.jsonl","method_counts.json")):continue
            if member.endswith("method_counts.json"):
                try:report["runtime"][member]={"method_counts":json.loads(z.read(member))}
                except ValueError:pass
                continue
            counts=collections.Counter();samples={};total=0;unmatched=0;owner={};last=None
            for r in read(z,member):
                total+=1;frame=r.get("frame")
                if frame!=last:owner={};last=frame
                if r.get("event")=="actor_draw":owner=r
                t=str(r.get("type",""));method=str(r.get("method",""));o=str(owner.get("type",""))
                g=groups(t) or groups(method) or groups(o)
                if not g:unmatched+=1;continue
                for k in g:
                    key=k+":"+ (method or t or o)
                    counts[key]+=1
                    v=samples.setdefault(key,[])
                    if len(v)<24:
                        row={x:r[x] for x in ("frame","draw","phase","event","type","method","elapsed_ms","position") if x in r}
                        row["owner"]=o
                        sp=r.get("sprite")
                        if isinstance(sp,dict):row["sprite"]={x:sp[x] for x in ("source","center","texture") if x in sp}
                        args=r.get("args")
                        if isinstance(args,list):row["args"]=[x for x in args if isinstance(x,(int,float,bool)) or isinstance(x,dict) and "X" in x and "Y" in x]
                        v.append(row)
            report["runtime"][member]={"records":total,"unmatched":unmatched,"counts":counts,"samples":samples}
        print("method coverage:",{k:len(v) for k,v in report["method_groups"].items()},flush=True)
    with a.output.open("x",encoding="utf-8") as f:json.dump(report,f,ensure_ascii=True,separators=(",",":"))
    print("REPORTS="+str(a.output))
if __name__=="__main__":main()
