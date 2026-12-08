#!/usr/bin/env python3
"""Local stereo PCM -> independent IMA ADPCM blocks, optional runtime fallback to PCM."""
import argparse, pathlib, struct, os, tempfile, warnings, sys
with warnings.catch_warnings():
    warnings.simplefilter('ignore', DeprecationWarning)
    import audioop
N=2048

def convert(src,dst):
    n=src.stat().st_size
    if n<4 or n%4 or n//4>0xffffffff: raise ValueError(f'Invalid stereo PCM: {src}')
    tmp=None
    try:
        with src.open('rb') as f, tempfile.NamedTemporaryFile(dir=dst.parent,delete=False) as out:
            tmp=pathlib.Path(out.name);out.write(struct.pack('<4sIII',b'JKAD',1,44100,n//4));state=[None,None]
            while True:
                raw=f.read(N*4)
                if not raw:break
                raw=raw+bytes(N*4-len(raw));parts=[audioop.tomono(raw,2,1,0),audioop.tomono(raw,2,0,1)]; headers=[];blocks=[]
                for c,p in enumerate(parts):
                    st=state[c] or (struct.unpack_from('<h',p)[0],0)
                    headers.append(struct.pack('<hBB',st[0],st[1],0));b,state[c]=audioop.lin2adpcm(p,2,st);blocks.append(b)
                out.write(b''.join(headers+blocks))
        os.replace(tmp,dst)
    finally:
        if tmp:tmp.unlink(missing_ok=True)
    return n,dst.stat().st_size

def main():
    p=argparse.ArgumentParser();p.add_argument('--data',type=pathlib.Path,default=pathlib.Path('build-fixed/game/data'));p.add_argument('--replace',action='store_true');a=p.parse_args();files=sorted(set(a.data.glob('campaign-*.music.pcm'))|set(a.data.glob('campaign-*-zone-*.pcm'))|set(a.data.glob('override.music.pcm')));before=after=0
    for i,src in enumerate(files,1):
        dst=src.with_suffix('.jka')
        if dst.exists() and not a.replace: print('Skip existing:',dst);continue
        n,m=convert(src,dst);before+=n;after+=m;print(f'[{i}/{len(files)}] {src.name}: {n:,} -> {m:,} B',flush=True)
    print(f'PCM {before:,} B -> ADPCM {after:,} B. PCM originals preserved. After PPSSPP validation move PCM music to a backup outside data/ to save disk space; SFX PCM must stay.')
if __name__=='__main__':main()
