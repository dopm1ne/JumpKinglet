#!/usr/bin/env python3
"""Import the original character-reveal sound locally, bounded mono PCM."""
import argparse, hashlib, json, os, tempfile, wave
from pathlib import Path
from export_xnb_audio import export_audio
EXPECTED="bbcd3ccfe29edd1654e598b9629d102a600d7722294bb40de132f26e515785ba"
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument("root",type=Path);p.add_argument("output",type=Path);p.add_argument("report",type=Path)
 a=p.parse_args();src=a.root/"Content/audio/talking.xnb"
 if not src.is_file():src=a.root/"audio/talking.xnb"
 if hashlib.sha256(src.read_bytes()).hexdigest()!=EXPECTED:raise ValueError("Speech cue source differs from audited reference")
 with tempfile.TemporaryDirectory() as tmp:
  wav=Path(tmp)/"talking.wav";meta=export_audio(src,wav)
  with wave.open(str(wav),"rb") as f:
   if f.getsampwidth()!=2 or f.getnchannels() not in (1,2) or f.getcomptype()!="NONE":raise ValueError("Unsupported original speech cue format")
   ch,rate=f.getnchannels(),f.getframerate()
   raw=f.readframes(f.getnframes())
  if ch!=1 or rate!=44100:
   import audioop
   if ch==2:raw=audioop.tomono(raw,2,0.5,0.5)
   if rate!=44100:raw,_=audioop.ratecv(raw,2,1,rate,44100,None)
  n=len(raw)//2;padded=(n+63)//64*64
  if not n or padded>16384:raise ValueError("Speech PCM exceeds native bound")
  raw=raw.ljust(padded*2,b"\0")
 a.output.parent.mkdir(parents=True,exist_ok=True)
 with tempfile.NamedTemporaryFile(dir=a.output.parent,delete=False) as f:
  pending=Path(f.name);f.write(raw)
 try:os.replace(pending,a.output)
 finally:pending.unlink(missing_ok=True)
 a.report.write_text(json.dumps({"source_sha256":EXPECTED,"original":meta,"mono_samples":n,"padded_samples":padded,"pcm_sha256":hashlib.sha256(raw).hexdigest(),"direct_pcm":ch==1 and rate==44100},indent=2),encoding="utf-8")
 print("TALKING_AUDIO_OK",n,padded)
if __name__=="__main__":main()
