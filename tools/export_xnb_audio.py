#!/usr/bin/env python3
"""Export standalone uncompressed XNB SoundEffect objects as RIFF WAVE, preserving codec bytes."""
import argparse, collections, json, os, struct, tempfile
from pathlib import Path
from inventory_assets import xnb_header, xnb_root_layout

U32=struct.Struct('<I')

def exact(f,n):
    b=f.read(n)
    if len(b)!=n: raise ValueError('truncated XNB')
    return b

def read_u32(f): return U32.unpack(exact(f,4))[0]

def export_audio(path, dest):
    with path.open('rb') as f:
        size=os.fstat(f.fileno()).st_size
        probe=f.read(4096); h=xnb_header(probe,size)
        if h.get('status')!='header_verified' or h.get('compression')!='none' or h.get('version')!=5 or h.get('platform')!='w':
            raise ValueError('expected uncompressed Windows XNB v5')
        reader,shared,offset=xnb_root_layout(probe)
        if reader!='Microsoft.Xna.Framework.Content.SoundEffectReader' or shared:
            raise ValueError('expected standalone SoundEffectReader')
        f.seek(offset); fmt_size=read_u32(f)
        if not 16<=fmt_size<=65536 or fmt_size==17: raise ValueError('invalid WAVEFORMATEX length')
        fmt=exact(f,fmt_size); tag,ch,rate,avg,align,bits=struct.unpack_from('<HHIIHH',fmt)
        if not (tag and 1<=ch<=32 and 1<=rate<=768000 and avg and align): raise ValueError('invalid audio format')
        if fmt_size>=18 and struct.unpack_from('<H',fmt,16)[0]>fmt_size-18: raise ValueError('truncated codec extension')
        n=read_u32(f); data_offset=f.tell()
        if size-data_offset!=n+12 or n==0: raise ValueError('invalid data length or unsupported trailer')
        if tag in (1,3) and n%align: raise ValueError('misaligned PCM')
        f.seek(data_offset+n); loop_start,loop_length,duration=struct.unpack('<iii',exact(f,12))
        if duration<0 or loop_start<0 or loop_length<0: raise ValueError('invalid audio metadata')
        f.seek(data_offset)
        wave_fmt=fmt[:16] if tag==1 and fmt_size==18 and fmt[16:18]==b'\0\0' else fmt
        chunks=[(b'fmt ',wave_fmt)]
        # Non-PCM WAVE convention: fact carries decoded sample count. For float PCM,
        # derive exactly from block alignment; for other codecs use duration estimate.
        # Omit fact for compressed codecs rather than inventing exact decoded counts.
        if tag==3: chunks.append((b'fact',U32.pack(n//align)))
        total=4+sum(8+len(b)+(len(b)&1) for _,b in chunks)+8+n+(n&1)
        if total>0xffffffff: raise ValueError('RIFF exceeds 4 GiB')
        dest.parent.mkdir(parents=True,exist_ok=True); tmp=None
        try:
            with tempfile.NamedTemporaryFile(dir=dest.parent,delete=False) as out:
                tmp=Path(out.name); out.write(b'RIFF'+U32.pack(total)+b'WAVE')
                for key,b in chunks:
                    out.write(key+U32.pack(len(b))+b+(b'\0' if len(b)&1 else b''))
                out.write(b'data'+U32.pack(n)); remaining=n
                while remaining:
                    block=exact(f,min(remaining,1024*1024));out.write(block);remaining-=len(block)
                if n&1: out.write(b'\0')
            tmp.replace(dest)
        finally:
            if tmp: tmp.unlink(missing_ok=True)
        return dict(codec_tag=tag,channels=ch,sample_rate=rate,bits_per_sample=bits,block_align=align,data_bytes=n,loop_start_raw=loop_start,loop_length_raw=loop_length,duration_ms=duration,pcm=(tag==1),playback_unverified=(tag!=1))

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--source',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();src=a.source.resolve();out=a.output.resolve()
    if not src.is_dir() or out.is_relative_to(src) or src.is_relative_to(out):p.error('source/output must be separate directories')
    out.mkdir(parents=True,exist_ok=True); inputs=[]; rows=[]
    for path in sorted(src.rglob('*')):
        if path.is_symlink() or not path.is_file() or path.suffix.lower()!='.xnb':continue
        with path.open('rb') as f: h=xnb_header(f.read(4096),path.stat().st_size)
        if h.get('root_reader')=='SoundEffectReader': inputs.append(path)
    for i,path in enumerate(inputs,1):
        rel=path.relative_to(src); dest=out/'audio'/(rel.as_posix()+'.wav');row={'path':rel.as_posix()}
        try:
            if not dest.resolve().is_relative_to(out): raise ValueError('unsafe destination')
            row.update(export_audio(path,dest),status='exported',exported=dest.relative_to(out).as_posix())
        except (ValueError,OSError,IndexError,struct.error) as e:row.update(status='error',error=str(e))
        rows.append(row);print(f'[{i}/{len(inputs)}] {row["status"]}: {rel}',flush=True)
    report={'summary':{'found':len(inputs),'statuses':dict(collections.Counter(x['status'] for x in rows)),'codecs':dict(collections.Counter(str(x['codec_tag']) for x in rows if 'codec_tag' in x))},'files':rows}
    (out/'audio-index.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8');print(json.dumps(report['summary'],indent=2));return int(any(x['status']=='error' for x in rows))

if __name__=='__main__':raise SystemExit(main())
