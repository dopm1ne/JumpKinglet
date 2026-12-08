#!/usr/bin/env python3
"""Archive a local production candidate whose exact files match a completed audit."""
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
from zipfile import ZipFile, ZIP_DEFLATED

from pbp_info import verify_production

PREFIX = "PSP/GAME/JUMPKINGLET/"
REQUIRED = {"campaign-4.pack", "campaign-4.terrain12", "reference253.bin",
            "ui201.bin", "ending257-preview.bin", "ending258-sky.bin",
            "ending291-wear.bin", "default-campaign.txt", "gameplay254.txt"}
EXTENSIONS = {".pack", ".terrain12", ".zones", ".jka", ".pcm", ".bin",
              ".txt", ".rgba8888", ".rgba4444", ".loop"}
SHA = re.compile(r"[0-9a-f]{64}", re.I)
COMMIT = re.compile(r"[0-9a-f]{40}", re.I)

def digest(path):
    with path.open("rb") as handle:
        return hashlib.file_digest(handle, "sha256").hexdigest()

def fields(raw):
    return dict(line.split("=",1) for line in raw.decode("utf-8-sig").splitlines() if "=" in line)

def package(report, lab_root, output):
    with ZipFile(report) as z:
        if len(z.namelist()) != len(set(z.namelist())):
            raise ValueError("duplicate report entries")
        if "jk-diag254-done.txt" not in z.namelist() or "jk-diag250-preflight-error.txt" in z.namelist():
            raise ValueError("audit did not exit; report is incomplete")
        meta = fields(z.read("run-metadata.txt"))
        candidate = fields(z.read("jk-diag287-beta-package.txt"))
        manifest = json.loads(z.read("jk-diag287-beta-data.json").decode("utf-8-sig"))
    commit = candidate.get("commit", "")
    run = meta.get("run_id", "")
    if (not COMMIT.fullmatch(commit) or meta.get("commit") != commit or
            not re.fullmatch(r"[0-9]{8}-[0-9]{6}-[0-9]{3}",run) or
            candidate.get("JK_DEV_TOOLS") != "OFF" or candidate.get("JK_EMBED_DEMO") != "OFF" or
            meta.get("suite") != "IntegratedAudit" or meta.get("recovery_only") != "0"):
        raise ValueError("requires a complete, traceable IntegratedAudit production candidate")
    # Never follow a path supplied by the report. Derive it under the known local lab.
    root = lab_root / run / "BETA-CANDIDATE" / "PSP" / "GAME" / "JumpKinglet"
    pbp = root / "EBOOT.PBP"
    expected = candidate.get("candidate_pbp_sha256", "")
    if pbp.is_symlink() or not SHA.fullmatch(expected) or digest(pbp) != expected.lower():
        raise ValueError("candidate EBOOT hash mismatch")
    release = meta.get("release", "")
    if release not in {"0.30.0", "0.90.0", "0.91.0", "0.92.0", "0.93.0", "0.94.0", "0.95.0", "0.96.0"}:
        raise ValueError("unsupported preview release")
    verify_production(pbp.read_bytes(), release)
    if not isinstance(manifest,list) or not manifest:
        raise ValueError("empty resource manifest")
    files = {PREFIX+"EBOOT.PBP":pbp}
    hashes = {PREFIX+"EBOOT.PBP":expected.lower()}
    names = set()
    for record in manifest:
        rel = PurePosixPath(record["path"].replace("\\","/"))
        if (len(rel.parts)!=2 or rel.parts[0]!="data" or
                not re.fullmatch(r"[A-Za-z0-9._-]+",rel.name) or rel.name in {".",".."} or
                rel.suffix.lower() not in EXTENSIONS or
                rel.name.lower().startswith(("diagnostic","developer","jk-diag","jk-shot","integrated-audit")) or
                rel.name in names):
            raise ValueError("unexpected resource path: "+str(rel))
        path = root / "data" / rel.name
        expected = record["sha256"]
        if (path.is_symlink() or not SHA.fullmatch(expected) or
                path.stat().st_size != record["bytes"] or digest(path) != expected.lower()):
            raise ValueError("resource hash mismatch: "+rel.name)
        files[PREFIX+str(rel)] = path
        hashes[PREFIX+str(rel)] = expected.lower()
        names.add(rel.name)
    if not REQUIRED <= names:
        raise ValueError("missing required campaign files")
    # Only the manifest is packaged: no saves, reports, local paths or arbitrary extras.
    output.mkdir(parents=True,exist_ok=True)
    archive = output / ("JumpKinglet-"+release+"-PSP-Full-"+commit[:12]+".zip")
    checksum = archive.with_suffix(".zip.sha256")
    if archive.exists() or checksum.exists():
        raise ValueError("output already exists")
    try:
        with ZipFile(archive,"x",ZIP_DEFLATED,compresslevel=6) as z:
            for name,path in sorted(files.items()):
                z.write(path,name)
            z.writestr("BUILD-PROVENANCE.txt",
                       "source_commit="+commit+"\nrun_id="+run+"\nstatus=preview_not_certified\n")
            z.writestr("SHA256SUMS","".join(h+"  "+n+"\n" for n,h in sorted(hashes.items())))
        with ZipFile(archive) as z:
            if z.testzip():
                raise ValueError("corrupt ZIP")
            for name,expected in hashes.items():
                with z.open(name) as handle:
                    if hashlib.file_digest(handle,"sha256").hexdigest()!=expected:
                        raise ValueError("resource changed during packaging: "+name)
        with checksum.open("x",encoding="ascii") as handle:
            handle.write(digest(archive)+"  "+archive.name+"\n")
    except Exception:
        archive.unlink(missing_ok=True)
        raise
    return archive, checksum

if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("report",type=Path)
    p.add_argument("lab",type=Path)
    p.add_argument("output",type=Path)
    a=p.parse_args()
    try:
        for file in package(a.report,a.lab,a.output):
            print(file)
    except (OSError,ValueError,KeyError,TypeError) as error:
        p.exit(1,str(error)+"\n")
