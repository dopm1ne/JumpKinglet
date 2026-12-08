#!/usr/bin/env python3
"""Catalog the full PC reference and staged PSP data; coverage is not equivalence."""
import argparse, collections, hashlib, json, pathlib, re, zipfile
def sha(p):
    h=hashlib.sha256()
    with p.open("rb") as f:
        for b in iter(lambda:f.read(1048576),b""):h.update(b)
    return h.hexdigest()
def records(z,n):
    with z.open(n) as f:
        for line in f:
            try:r=json.loads(line)
            except (ValueError,UnicodeError):continue
            if isinstance(r,dict):yield r
def group(t):
    for name,pat in [
      ("startup_ui",r"TitleScreen|IntroState|NexileLogo|FadeText|PauseMenu|MenuController|GameManager.GameLoop"),
      ("physics_animation",r"Player\.|PlayerValues|BodyComp|BlockBehaviours|KingSprite|PlayerSprites"),
      ("collision_world",r"Level\.|Collision|Block|Slope|Camera"),
      ("secrets_npc",r"Raven|OldMan|Merchant|WorldItem|Dialogue|Inventory|Item"),
      ("audio",r"Sound|Audio|Music|SFX"),
      ("save_settings",r"Save|Preferences|Settings|Checkpoint|Statistics"),
      ("ending",r"Ending|Credits|StatsScreen"),
      ("environment",r"Weather|Particles|Props|Scrolling|LocationText|ScreenShake"),
      ("platform",r"Game1|JumpGame|Controller|Sprite|Texture|Render"),
      ("out_of_scope",r"Workshop|Achievement|Ghost|NewBabe|Modding|Steam")]:
        if re.search(pat,t,re.I):return name
    return "unclassified"
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("capture",type=pathlib.Path);p.add_argument("content",type=pathlib.Path);p.add_argument("data",type=pathlib.Path);p.add_argument("output",type=pathlib.Path)
    a=p.parse_args()
    if not a.content.is_dir() or not a.data.is_dir():p.error("missing content or staged data")
    report={"capture_sha256":sha(a.capture),"scope":"Main Babe 43 rooms; other campaign assets catalogued only, not promised","methods":[],"method_groups":{},"runtime":{},"original_assets":[],"staged_assets":[],"rooms":[],"note":"All method identities and file inventories; method presence or asset presence does not establish behavioral or pixel parity. Unclassified is not a missing implementation."}
    with zipfile.ZipFile(a.capture) as z:
        counts=collections.Counter()
        for r in records(z,"full_il.jsonl"):
            t=str(r.get("type",""));n=str(r.get("name",""))
            if not t or not n:continue
            g=group(t);counts[g]+=1
            report["methods"].append([g,t,n,str(r.get("signature",""))])
        report["method_groups"]=counts
        for n in z.namelist():
            if not n.startswith("runtime/") or not n.endswith(".jsonl"):continue
            if not re.search(r"physics_ticks|detail_frames|runtime_events|collision_geometry|hook_status",n):continue
            c=collections.Counter();ph=collections.Counter();nrows=0
            for r in records(z,n):
                nrows+=1
                c[str(r.get("event") or r.get("method") or r.get("type") or "unlabelled")]+=1
                ph[str(r.get("phase") or "unlabelled")]+=1
            report["runtime"][n]={"rows":nrows,"events":dict(c.most_common(200)),"phases":dict(ph.most_common(200))}
    for f in sorted(a.content.rglob("*")):
        if f.is_symlink() or not f.is_file():continue
        rel=f.relative_to(a.content).as_posix()
        if rel.split("/")[0].lower() in ("saves","savesperma","jkmods"):continue
        report["original_assets"].append({"path":rel,"bytes":f.stat().st_size})
    for f in sorted(a.data.rglob("*")):
        if f.is_symlink() or not f.is_file():continue
        rel=f.relative_to(a.data).as_posix()
        # Staged data only, never scan save files or other personal locations.
        report["staged_assets"].append({"path":rel,"bytes":f.stat().st_size,"sha256":sha(f)})
    for i in range(43):
        # Asset names are indexed from original screen ID 0..42, not native room order.
        paths=[r["path"] for r in report["original_assets"] if re.fullmatch(r"screens/(?:background/bg|midground/mg|foreground/fg)"+str(i)+r"\.xnb",r["path"],re.I)]
        report["rooms"].append({"source_screen":i,"campaign_screen":i+1,"candidate_layers":paths,"status":"inventory_only"})
    with a.output.open("x",encoding="utf-8") as f:json.dump(report,f,separators=(",",":"),ensure_ascii=True)
    print("CATALOG",len(report["methods"]),"methods;",len(report["original_assets"]),"original files;",len(report["staged_assets"]),"staged files")
if __name__=="__main__":main()
