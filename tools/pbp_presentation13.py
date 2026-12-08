#!/usr/bin/env python3
"""Inject optional local XMB presentation into a PBP, preserving PARAM.SFO and executable."""
import argparse,pathlib,struct,os,tempfile

def repack(pbp,art):
    b=pbp.read_bytes();magic,version,*offsets=struct.unpack_from('<4sI8I',b)
    if magic!=b'\0PBP' or offsets[0]!=40 or offsets!=sorted(offsets) or offsets[-1]>len(b):raise ValueError('Invalid PBP')
    sections=[b[x:y] for x,y in zip(offsets,offsets[1:]+[len(b)])]
    for i,name in [(1,'ICON0.PNG'),(4,'PIC1.PNG'),(5,'SND0.AT3')]:
        f=art/name
        if not f.is_file():continue
        raw=f.read_bytes()
        if i in (1,4):
            if raw[:8]!=b'\x89PNG\r\n\x1a\n':raise ValueError('Invalid PNG: '+name)
            wh=struct.unpack_from('>II',raw,16)
            if wh!=((144,80) if i==1 else (480,272)):raise ValueError('Invalid dimensions: '+name)
        else:
            if raw[:4]!=b'RIFF' or raw[8:12]!=b'WAVE' or len(raw)>500000:raise ValueError('SND0 must be a small ATRAC3 RIFF')
            pos=12;codec=None
            while pos+8<=len(raw):
                tag,size=struct.unpack_from('<4sI',raw,pos);end=pos+8+size
                if end>len(raw):raise ValueError('Truncated RIFF chunk')
                if tag==b'fmt ' and size>=2:codec=struct.unpack_from('<H',raw,pos+8)[0];break
                pos=end+(size&1)
            if codec!=0x270:raise ValueError('SND0 requires ATRAC3; PCM WAV is not supported')
        sections[i]=raw
    n=40;starts=[]
    for s in sections:starts.append(n);n+=len(s)
    result=struct.pack('<4sI8I',magic,version,*starts)+b''.join(sections)
    if result!=b:
        with tempfile.NamedTemporaryFile(dir=pbp.parent,delete=False) as f:f.write(result);tmp=f.name
        os.replace(tmp,pbp)
    print('XMB presentation:',pbp)
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('pbp',type=pathlib.Path);p.add_argument('art',type=pathlib.Path);a=p.parse_args();repack(a.pbp,a.art)
