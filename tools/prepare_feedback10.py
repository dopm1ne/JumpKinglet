#!/usr/bin/env python3
"""Prepare local original sound effects and a particle strip. No source assets distributed."""
import argparse, pathlib, subprocess, tempfile, os
from PIL import Image
from pack_assets import swizzled
N=12288
NAMES=('king_jump','king_land','king_bump','king_splat')
def main():
 p=argparse.ArgumentParser();p.add_argument('--converted',type=pathlib.Path,required=True);p.add_argument('--data',type=pathlib.Path,default=pathlib.Path('build-fixed/game/data'));a=p.parse_args();a.data.mkdir(parents=True,exist_ok=True)
 out=bytearray()
 for name in NAMES:
  src=a.converted/'audio/audio/jump_king'/f'{name}.xnb.wav'
  b=subprocess.check_output(['ffmpeg','-nostdin','-loglevel','error','-i',str(src),'-ac','1','-ar','44100','-f','s16le','-'])
  if not b or len(b)%2 or len(b)>2*N:raise ValueError(f'{name}: unsupported length {len(b)}; no truncation performed')
  out.extend(b);out.extend(bytes(2*N-len(b)));print(name,len(b)//2,'samples')
 with Image.open(a.converted/'textures/particles/jump_particle.xnb.png') as im:
  if im.size!=(160,32):raise ValueError(f'Unexpected particle sheet {im.size}')
  canvas=Image.new('RGBA',(256,32));canvas.paste(im.convert('RGBA'),(0,0));tex=(256,32,4,0x28,canvas.tobytes('raw','BGRA'))
  particles=bytes(swizzled(tex,0,32,256,True))
 for name,data in [('king-sfx10.pcm',out),('jump-particles10.rgba4444',particles)]:
  target=a.data/name
  with tempfile.NamedTemporaryFile(dir=a.data,delete=False) as f:f.write(data);tmp=f.name
  os.replace(tmp,target);print(target,len(data),'bytes')
if __name__=='__main__':main()
