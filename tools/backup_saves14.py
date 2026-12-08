#!/usr/bin/env python3
"""Create a new verified backup of saves/options; never edit source or restore automatically."""
import argparse,datetime,hashlib,json,pathlib,shutil
p=argparse.ArgumentParser();p.add_argument('--game',type=pathlib.Path,default=pathlib.Path('build-fixed/game'));p.add_argument('--output',type=pathlib.Path,default=pathlib.Path('build-fixed/backups/save-exports'));a=p.parse_args()
if not a.game.is_dir():p.error('Game folder not found')
files=sorted({*a.game.glob('*.sav'),*a.game.glob('*.cfg'),*a.game.glob('*.rpl')});files=[f for f in files if f.is_file()]
if not files:print('No save/config files found; nothing to back up.');raise SystemExit(0)
out=a.output/datetime.datetime.now().strftime('%Y%m%d-%H%M%S-%f');out.mkdir(parents=True,exist_ok=False);manifest=[]
for f in files:
    data=f.read_bytes();dest=out/f.name;dest.write_bytes(data);digest=hashlib.sha256(data).hexdigest()
    if hashlib.sha256(dest.read_bytes()).hexdigest()!=digest:raise RuntimeError('Verification failed: '+f.name)
    manifest.append({'file':f.name,'bytes':len(data),'sha256':digest})
(out/'manifest.json').write_text(json.dumps(manifest,indent=2));print(f'{len(files)} files copied and SHA-256 verified: {out}')
