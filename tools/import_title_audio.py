#!/usr/bin/env python3
"""Convert the original title hit locally without lossy conversion or truncation."""
import argparse
import hashlib
import tempfile
import wave
from pathlib import Path
from export_xnb_audio import export_audio

SOURCE_SHA256="6676c6e405c16e185d8c160334052e842dffe9dd77269dff024e56fcda0192e3"
SAMPLES=43218
PADDED=(SAMPLES+63)//64*64

def pcm_from_wave(path):
    with wave.open(str(path),"rb") as w:
        if (w.getnchannels(),w.getsampwidth(),w.getframerate(),w.getnframes(),w.getcomptype())!=(1,2,44100,SAMPLES,"NONE"):
            raise ValueError("Unexpected original title audio format")
        raw=w.readframes(SAMPLES)
        if len(raw)!=2*SAMPLES:
            raise ValueError("Truncated title audio")
    return raw.ljust(PADDED*2,b"\0")

def build(root,out):
    source=root/"Content/audio/gui_sfx/title_hit.xnb"
    if not source.is_file():
        source=root/"audio/gui_sfx/title_hit.xnb"
    if hashlib.sha256(source.read_bytes()).hexdigest()!=SOURCE_SHA256:
        raise ValueError("Title hit source is not the audited original version")
    out.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        wav=Path(tmp)/"title.wav"
        export_audio(source,wav)
        pcm=pcm_from_wave(wav)
    with tempfile.NamedTemporaryFile(dir=out.parent,delete=False) as f:
        pending=Path(f.name);f.write(pcm)
    try:
        pending.replace(out)
    finally:
        pending.unlink(missing_ok=True)
    print(f"TITLE_AUDIO_OK: {SAMPLES} original samples, {PADDED} PSP samples, {len(pcm)} bytes")
if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("original",type=Path)
    p.add_argument("output",type=Path)
    a=p.parse_args();build(a.original,a.output)
