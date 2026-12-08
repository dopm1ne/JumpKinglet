#!/usr/bin/env python3
"""Import the audited opening cue locally, without distributing original sound."""
import argparse, hashlib, json, os, tempfile, wave
from pathlib import Path
from export_xnb_audio import export_audio
from prepare_campaign_music import prepare
EXPECTED="fb82febf8c3bb67a2dd3b269a75449f04d0e1ef73d3e26da9e11c29cd05180e3"
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("root",type=Path);p.add_argument("output",type=Path);p.add_argument("report",type=Path)
    a=p.parse_args()
    src=a.root/"Content/audio/music/opening theme.xnb"
    if not src.is_file():src=a.root/"audio/music/opening theme.xnb"
    if hashlib.sha256(src.read_bytes()).hexdigest()!=EXPECTED:raise ValueError("Opening cue does not match audited version")
    a.output.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        wav=Path(tmp)/"opening.wav";meta=export_audio(src,wav)
        direct=False
        if meta["codec_tag"]==1 and meta["bits_per_sample"]==16 and meta["sample_rate"]==44100:
            with wave.open(str(wav),"rb") as f:
                raw=f.readframes(f.getnframes());ch=f.getnchannels()
            if ch==1:
                import audioop
                raw=audioop.tostereo(raw,2,1,1)
            if ch in (1,2):
                if not raw or len(raw)%4:raise ValueError("Invalid opening PCM")
                with tempfile.NamedTemporaryFile(dir=a.output.parent,delete=False) as f:
                    pending=Path(f.name);f.write(raw)
                try:os.replace(pending,a.output)
                finally:pending.unlink(missing_ok=True)
                direct=True
        if not direct:prepare(wav,a.output)
    size=a.output.stat().st_size
    a.report.write_text(json.dumps({"source_sha256":EXPECTED,"original":meta,"output_bytes":size,"frames":size//4,"seconds":size/176400,"pcm_sha256":hashlib.sha256(a.output.read_bytes()).hexdigest(),"direct_pcm":direct,"loop":False},indent=2),encoding="utf-8")
    print("OPENING_AUDIO_OK",size)
if __name__=="__main__":main()
