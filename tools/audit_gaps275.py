#!/usr/bin/env python3
"""Extract remaining exact PC behavior operands, not a repeat of full catalog."""
import argparse,json,pathlib,re,zipfile,xml.etree.ElementTree as ET,hashlib
MATCH=re.compile(r"IsPlayerClose|RavenPosition|RavenState|RavenComp|RavenFlee|WorldItemComp|WorldItemFactory|WorldItemState|GoldringEntity|BasicWorldItemEntity|RavenSprites|OldManState|OldManComp|OldManEntity|OldManSettings|OldManHitbox|SayLine|MerchantEntity|MerchantComp|IdleAnim|FailState|AirAnim|WalkAnim|RaymanWallEntity|RayManSFX|^JumpKing\.Timer$|^JumpKing\.Util\.(?:PauseNode|PauseRandom)|JKSound|NormalEnding\.|GameEnding")
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument("capture",type=pathlib.Path);p.add_argument("content",type=pathlib.Path);p.add_argument("output",type=pathlib.Path)
 a=p.parse_args();report={"methods":[],"raven_positions":[],"note":"Only missing raven behavior methods, scoped original parameters; no original binaries, images, sounds or copied dialogue text. Method inspection is not a new gameplay capture."}
 with zipfile.ZipFile(a.capture) as z,z.open("full_il.jsonl") as f:
  for line in f:
   r=json.loads(line);t=str(r.get("type",""))
   name=str(r.get("name",""))
   # Previous pass searched type names only, missing IsPlayerClose as a method.
   if not (name=="IsPlayerClose" or re.search(r"Raven(?:Entity|Content|Settings|Fly|BT)",t)):continue
   ops=[]
   for ins in r.get("instructions",[]):
    op=str(ins.get("op",ins.get("opcode","")));v=ins.get("value")
    if op=="ldstr":v=None
    if not isinstance(v,(str,int,float,bool,type(None))):v=str(v)[:240]
    ops.append([ins.get("offset"),op,v])
   report["methods"].append({"type":t,"name":r.get("name"),"operations":ops})
 src=a.content/"props/textures/raven/raven.ravset"
 if src.is_file():
  raw=src.read_bytes();root=ET.fromstring(raw);report["raven_sha256"]=hashlib.sha256(raw).hexdigest()
  for r in root.findall("positions/RavenPosition"):
   row={}
   for field in ("screen","position/X","position/Y","trigger_distance","treasure","look_direction","fly_direction"):
    row[field]=r.findtext(field)
   report["raven_positions"].append(row)
  report["raven_settings"]={k:root.findtext(k) for k in ("texture","item","fly_sfx")}
 else:report["raven_status"]="missing"
 with a.output.open("x",encoding="utf-8") as f:json.dump(report,f,ensure_ascii=True,separators=(",",":"))
 print("DELTA_REFERENCE",len(report["methods"]),"methods",len(report["raven_positions"]),"perches")
if __name__=="__main__":main()
