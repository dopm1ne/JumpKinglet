#!/usr/bin/env python3
"""Fail-closed structural and resource provenance check for a staged hardware beta."""
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
from zipfile import ZipFile

from embed_xmb import sections, validate_png, sound_info
from pbp_info import verify_production
from prepare_packed93 import decode as decode_packed, HEADER as PACKED_HEADER, LIMIT as PACKED_LIMIT

# All observed parallax rooms use matching raw and indexed sidecars.
PARALLAX = (4,5,6,14,15,16,17,18,19,20,21,22,23,24,25,40,41,42)
REQUIRED = {
    "campaign-4.pack", "campaign-4.terrain12", "campaign-4.zones",
    "reference253.bin", "ui201.bin", "dialogue201.bin", "npc13.bin",
    "ending257-preview.bin", "ending258-sky.bin", "ending291-wear.bin",
    "title-hit257.pcm", "king-sfx10.pcm", "menu13.music.jka",
    "default-campaign.txt", "gameplay254.txt", "ending-integration259.txt",
    "motion268-mode.txt", "perf212-mode.txt",
}
REQUIRED.update(f"campaign-4-zone-{n}.jka" for n in range(1,24))
REQUIRED.update(f"{kind}-{n:02d}.bin" for kind in ("parallax19","clut231") for n in PARALLAX)
CONFIGS = {
    "default-campaign.txt": "4", "gameplay254.txt": "candidate",
    "ending-integration259.txt": "1", "motion268-mode.txt": "3",
    "perf212-mode.txt": "0", "renderer-hybrid.txt": "1",
    "integrated-runtime287.txt": "1",
}
SIZES = {"ending257-preview.bin":606016,"ending258-sky.bin":786496,
         "ending291-wear.bin":537664,"ui201.bin":173444}
EXTENSIONS = {".pack",".terrain12",".zones",".jka",".pcm",".bin",
              ".rgba8888",".rgba4444",".loop",".txt"}

def digest(path):
    with path.open("rb") as handle:
        return hashlib.file_digest(handle,"sha256").hexdigest()

def check_baseline(report, assets):
    with ZipFile(report) as z:
        meta=dict(line.split("=",1) for line in z.read("run-metadata.txt").decode("utf-8-sig").splitlines() if "=" in line)
        if meta.get("suite")!="IntegratedAudit" or meta.get("recovery_only")!="0" or "jk-diag254-done.txt" not in z.namelist():
            raise ValueError("baseline requires a complete IntegratedAudit")
        records=json.loads(z.read("jk-diag287-beta-data.json").decode("utf-8-sig"))
    expected={}
    for record in records:
        rel=PurePosixPath(record["path"].replace("\\","/"))
        if len(rel.parts)!=2 or rel.parts[0]!="data" or rel.name in expected:
            raise ValueError("invalid baseline manifest path")
        if rel.name not in CONFIGS:
            expected[rel.name]=(record["bytes"],record["sha256"].lower())
    # Derivatives are separately checked byte-for-byte against their originals.
    actual={k:(v["bytes"],v["sha256"]) for k,v in assets.items() if k not in CONFIGS and not re.fullmatch(r"parallax93-\d{2}\.bin",k)}
    expected={k:v for k,v in expected.items() if not re.fullmatch(r"parallax93-\d{2}\.bin",k)}
    if not expected or actual!=expected:
        changed=sorted(k for k in expected.keys()|actual.keys() if expected.get(k)!=actual.get(k))
        raise ValueError("baseline resources differ: "+", ".join(changed))
    return {"source_commit":meta["commit"],"run_id":meta["run_id"],"matching_assets":len(actual)}

def check(stage, release, commit, baseline=None):
    if not re.fullmatch(r"[0-9a-f]{40}",commit):
        raise ValueError("invalid source commit")
    eboot=stage/"EBOOT.PBP"
    if eboot.is_symlink():
        raise ValueError("symlink executable")
    raw=eboot.read_bytes()
    identity=verify_production(raw,release)
    parts=sections(raw)
    validate_png(parts[1],(144,80))
    validate_png(parts[4],(480,272))
    if any(parts[i] for i in (2,3,7)):
        raise ValueError("unexpected XMB/PSAR section")
    sound=sound_info(parts[5]) if parts[5] else None
    data=stage/"data"
    if data.is_symlink():
        raise ValueError("symlink data directory")
    assets={}
    for path in sorted(data.iterdir()):
        name=path.name
        if (path.is_symlink() or not path.is_file() or
            not re.fullmatch(r"[A-Za-z0-9._-]+",name) or
            path.suffix.lower() not in EXTENSIONS or
            (path.suffix.lower()==".txt" and name not in CONFIGS)):
            raise ValueError("unexpected staged resource: "+name)
        size=path.stat().st_size
        if not size or (name in SIZES and size!=SIZES[name]):
            raise ValueError("incorrect resource size: "+name)
        if name in CONFIGS and path.read_text(encoding="ascii").strip()!=CONFIGS[name]:
            raise ValueError("unexpected runtime flag: "+name)
        assets[name]={"bytes":size,"sha256":digest(path)}
    for name in assets:
        match=re.fullmatch(r"parallax93-(\d{2})\.bin",name)
        if not match:continue
        screen=int(match.group(1))
        original=data/f"parallax19-{screen:02d}.bin"
        if screen not in PARALLAX or assets[name]["bytes"]>PACKED_LIMIT+PACKED_HEADER+4096 or not original.is_file() or original.stat().st_size>PACKED_LIMIT+PACKED_HEADER or decode_packed((data/name).read_bytes(),screen)!=original.read_bytes():
            raise ValueError("invalid packed derivative: "+name)
    missing=REQUIRED-assets.keys()
    if missing:
        raise ValueError("missing required resources: "+", ".join(sorted(missing)))
    if ("renderer-hybrid.txt" in assets)!=("integrated-runtime287.txt" in assets):
        raise ValueError("incomplete hybrid runtime flags")
    prior=check_baseline(baseline,assets) if baseline else None
    return {"status":"structural_pass_not_hardware_certified","commit":commit,
            "release":identity["release"],"pbp_sha256":hashlib.sha256(raw).hexdigest(),
            "executable_sha256":identity["executable_sha256"],
            "icon_sha256":hashlib.sha256(parts[1]).hexdigest(),
            "picture_sha256":hashlib.sha256(parts[4]).hexdigest(),
            "sound":sound,"runtime":"hybrid" if "renderer-hybrid.txt" in assets else "baseline",
            "baseline":prior,"data":assets}

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("stage",type=Path)
    p.add_argument("--release",required=True)
    p.add_argument("--commit",required=True)
    p.add_argument("--report",type=Path,required=True)
    p.add_argument("--baseline-report",type=Path)
    a=p.parse_args()
    try:
        result=check(a.stage,a.release,a.commit,a.baseline_report)
        with a.report.open("x",encoding="utf-8") as handle:
            json.dump(result,handle,indent=2,sort_keys=True)
        print("BETA_PREFLIGHT_OK",len(result["data"]),"resources",result["pbp_sha256"])
    except (OSError,ValueError,KeyError,TypeError) as error:
        p.exit(1,str(error)+"\n")

if __name__=="__main__":
    main()
