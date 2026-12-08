#!/usr/bin/env python3
"""Import three local UI clips, no proprietary data in the patch."""
import argparse, os, tempfile, wave
from PIL import Image
from prepare_parallax19 import swizzle
from pathlib import Path
N=22016
NAMES=('menu_open','selectA','menu_confirm')
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--converted',type=Path,required=True)
    p.add_argument('--data',type=Path,default=Path('build-fixed/game/data'))
    a=p.parse_args(); out=bytearray()
    chrome=Image.new('RGBA',(64,64))
    for name,dim,xy in [('frame',(48,48),(0,0)),('cursor',(16,14),(48,0))]:
        src=a.converted/'textures/gui'/f'{name}.xnb.png'
        with Image.open(src) as im:
            if im.size!=dim:raise SystemExit(f'Unexpected dimensions: {src}')
            chrome.paste(im.convert('RGBA'),xy)
    chrome_bytes=swizzle(chrome,64,64,True)
    for name in NAMES:
        matches=[f for f in a.converted.rglob(name+'.xnb.wav') if f.parent.name.lower()=='gui_sfx']
        if len(matches)!=1: raise SystemExit(f'Expected exactly one local gui_sfx/{name}.xnb.wav; found {len(matches)}')
        with wave.open(str(matches[0]),'rb') as wav:
            if (wav.getnchannels(),wav.getframerate(),wav.getsampwidth(),wav.getcomptype())!=(1,44100,2,'NONE'):raise SystemExit(f'Unexpected audio format: {matches[0]}')
            b=wav.readframes(wav.getnframes())
        if not b or len(b)%2 or len(b)>2*N: raise SystemExit(f'Invalid clip length: {name} ({len(b)} bytes)')
        out.extend(b);out.extend(bytes(2*N-len(b)));print(name,len(b)//2,'samples')
    a.data.mkdir(parents=True,exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=a.data,delete=False) as f:
        f.write(out); tmp=f.name
    dest=a.data/'ui-sfx203.pcm';os.replace(tmp,dest);print(dest,len(out),'bytes')
    with tempfile.NamedTemporaryFile(dir=a.data,delete=False) as f:
        f.write(chrome_bytes);tmp=f.name
    dest=a.data/'ui-chrome203.bin';os.replace(tmp,dest);print(dest,len(chrome_bytes),'bytes')
if __name__=='__main__':main()
