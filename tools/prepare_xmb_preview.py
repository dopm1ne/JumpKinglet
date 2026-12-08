#!/usr/bin/env python3
"""Extract at most 30 seconds of the locally installed menu track as PCM WAV."""
import argparse
import hashlib
from pathlib import Path
import struct
import wave
import json

RATE=44100
BLOCK=2048
BLOCK_BYTES=2056

def extract(data, output, seconds=30):
    if not 1<=seconds<=30:
        raise ValueError("preview duration must be 1..30 seconds")
    pcm=data/"menu13.music.pcm"
    jka=data/"menu13.music.jka"
    cap=seconds*RATE
    if jka.is_file():
        import audioop
        source=jka
        with source.open("rb") as f:
            header=f.read(16)
            if len(header)!=16:
                raise ValueError("short JKA header")
            magic,version,rate,total=struct.unpack("<4sIII",header)
            if (magic,version,rate)!=(b"JKAD",1,RATE) or not total or source.stat().st_size!=16+((total+BLOCK-1)//BLOCK)*BLOCK_BYTES:
                raise ValueError("invalid menu JKA")
            frames=min(cap,total)
            chunks=[]
            for _ in range((frames+BLOCK-1)//BLOCK):
                raw=f.read(BLOCK_BYTES)
                if len(raw)!=BLOCK_BYTES:
                    raise ValueError("short JKA block")
                states=[struct.unpack_from("<hBB",raw,i*4) for i in range(2)]
                if any(i>88 or reserved for _,i,reserved in states):
                    raise ValueError("invalid JKA ADPCM state")
                left=audioop.adpcm2lin(raw[8:1032],2,states[0][:2])[0]
                right=audioop.adpcm2lin(raw[1032:2056],2,states[1][:2])[0]
                chunks.append(audioop.add(audioop.tostereo(left,2,1,0),audioop.tostereo(right,2,0,1),2))
            audio=b"".join(chunks)[:frames*4]
    elif pcm.is_file():
        source=pcm
        size=source.stat().st_size
        if size<4 or size%4:
            raise ValueError("invalid menu PCM")
        with source.open("rb") as f:audio=f.read(cap*4)
        frames=len(audio)//4
    else:
        raise ValueError("local menu13.music.jka/pcm not found")
    if len(audio)!=frames*4 or not frames:
        raise ValueError("invalid preview length")
    # Exclusive create; original local assets stay unchanged.
    with output.open("xb") as handle:
        with wave.open(handle,"wb") as out:
            out.setnchannels(2);out.setsampwidth(2);out.setframerate(RATE);out.writeframes(audio)
    with source.open("rb") as f:source_hash=hashlib.file_digest(f,"sha256").hexdigest()
    return {"source":source.name,"source_sha256":source_hash,"frames":frames,
            "seconds":frames/RATE,"wav_sha256":hashlib.sha256(output.read_bytes()).hexdigest(),
            "note":"local menu track; ATRAC encoding and physical XMB validation separate"}

if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("data",type=Path);p.add_argument("output",type=Path)
    p.add_argument("--seconds",type=int,default=30);p.add_argument("--report",type=Path)
    a=p.parse_args();r=extract(a.data,a.output,a.seconds)
    if a.report:
        with a.report.open("x",encoding="utf-8") as f:json.dump(r,f,indent=2)
    print(json.dumps(r))
