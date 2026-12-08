#!/usr/bin/env python3
"""Create streamed, local PCM mixes from the original ambience configuration.
The mixes restart at zone changes; no original fades or independent loop phases yet.
"""
import argparse, json, pathlib, subprocess, tempfile, xml.etree.ElementTree as ET, os

def sections(xml,rooms=43):
    root=ET.parse(xml).getroot(); result=[]; n=0
    for zone in root.findall('sections/AmbienceSave'):
        count=int(zone.findtext('screens')); tracks=[]
        if not 1<=count<=64: raise ValueError('Invalid screen span')
        for track in zone.findall('ambience/Ambience'):
            name=track.findtext('name'); volume=float(track.findtext('volume'))
            if not name or pathlib.Path(name).name!=name or '\\' in name or not 0<=volume<=2:raise ValueError('Invalid audio entry')
            if volume>0:tracks.append((name,volume))
        result.append((n,min(n+count,rooms),tracks));n+=count
        if n>=rooms:break
    if n<rooms:raise ValueError('XML does not cover requested rooms')
    return result

def mix(tracks, source, path, seconds):
    command=['ffmpeg','-nostdin','-hide_banner','-loglevel','error','-y']; filters=[]
    for i,(name,volume) in enumerate(tracks):
        wav=source/f'{name}.xnb.wav'
        if not wav.is_file():raise FileNotFoundError(wav)
        command+=['-stream_loop','-1','-i',str(wav)]
        filters.append(f'[{i}:a]aresample=44100,aformat=sample_fmts=fltp:channel_layouts=stereo,volume={volume}[a{i}]')
    if tracks:
        filters.append(''.join(f'[a{i}]' for i in range(len(tracks)))+f'amix=inputs={len(tracks)}:normalize=0,alimiter=limit=0.95[out]')
        command+=['-filter_complex',';'.join(filters),'-map','[out]']
    else:command+=['-f','lavfi','-i','anullsrc=r=44100:cl=stereo']
    command+=['-t',str(seconds),'-ac','2','-ar','44100','-f','s16le',str(path)]
    subprocess.run(command,check=True)
    if path.stat().st_size!=seconds*44100*4:raise ValueError(f'Unexpected PCM length: {path}')

def main():
    p=argparse.ArgumentParser();p.add_argument('--content',type=pathlib.Path,required=True);p.add_argument('--converted',type=pathlib.Path,required=True);p.add_argument('--data',type=pathlib.Path,default=pathlib.Path('build-fixed/game/data'));p.add_argument('--slot',type=int,default=4,choices=range(1,9));p.add_argument('--seconds',type=int,default=60);a=p.parse_args()
    if not 10<=a.seconds<=600:p.error('Use 10-600 seconds per zone')
    source=a.converted/'audio/audio/background'; data=a.data; zones=sections(a.content/'audio/background/data/values.xml');mapping=bytearray(64)
    dest=data/f'campaign-{a.slot}.zones'
    if dest.exists():p.error('Zone map already exists; not overwriting')
    if not (data/f'campaign-{a.slot}.pack').is_file():p.error('Campaign pack missing')
    if any((data/f'campaign-{a.slot}-zone-{i}.pcm').exists() for i in range(1,len(zones)+1)):p.error('Zone files already exist; not overwriting')
    for _,_,tracks in zones:
        for name,_ in tracks:
            if not (source/f'{name}.xnb.wav').is_file():p.error(f'Missing audio: {name}')
    with tempfile.TemporaryDirectory(dir=data) as tmp:
        tmp=pathlib.Path(tmp)
        for i,(start,end,tracks) in enumerate(zones,1):
            print(f'[{i}/{len(zones)}] Screens {start+1}-{end}: '+', '.join(x[0] for x in tracks),flush=True)
            mix(tracks,source,tmp/f'campaign-{a.slot}-zone-{i}.pcm',a.seconds)
            mapping[start:end]=bytes([i])*(end-start)
        for path in tmp.iterdir():os.replace(path,data/path.name)
        dest.write_bytes(mapping)
    print(f'{len(zones)} zone loops prepared; {a.seconds} seconds each; actual fades and individual phase continuity not implemented.')
if __name__=='__main__':main()
