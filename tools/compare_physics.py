#!/usr/bin/env python3
"""Create an A/B physics variant of a local JKP3 campaign, retaining all art/audio."""
import argparse
from pathlib import Path
import shutil
import struct

FIELDS = ('walk','gravity','terminal','hardLanding','recovery','chargeFrames','jumpX','chargeX','jumpY','chargeY','rebound')
# 256 fixed-point units per pixel; provisional calibration at 60 Hz.
PROFILE = (358,66,2560,2560,12,36,896,0,1,62,128)
TITLE = b'KING PHYSICS B'

def variant(data):
    if len(data) < 16:
        raise ValueError('Paquete truncado')
    magic, rooms, _, _ = struct.unpack_from('<4sIII', data)
    if magic != b'JKP3' or not 1 <= rooms <= 64:
        raise ValueError('Se requiere un paquete JKP3 de JumpKinglet 0.7')
    offset = 16 + 7*68 + 3*4096*2 + 256*256*4 + 64*12 + 3*rooms*45*8
    roominfo = offset + 68
    end = roominfo + rooms*372 + rooms*40
    if len(data) < end:
        raise ValueError('Metadatos incompletos')
    flags = [struct.unpack_from('<I', data, roominfo+i*372)[0] for i in range(rooms)]
    if any(f not in (0,1) for f in flags) or len(data) != end + (rooms+sum(flags))*512*384*2:
        raise ValueError('Tamaño o capas del paquete no válidos')
    old = struct.unpack_from('<11i', data, offset+24)
    out = bytearray(data)
    struct.pack_into('<24s11i',out,offset,TITLE,*PROFILE)
    return bytes(out), old, offset

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--source-slot', type=int, default=1, choices=range(1,9))
    p.add_argument('--target-slot', type=int, default=2, choices=range(1,9))
    p.add_argument('--data', type=Path, default=Path('build-fixed/game/data'))
    a = p.parse_args()
    if a.source_slot == a.target_slot:
        p.error('Los slots deben ser distintos')
    src = a.data / f'campaign-{a.source_slot}.pack'
    dst = a.data / f'campaign-{a.target_slot}.pack'
    music = a.data / f'campaign-{a.source_slot}.music.pcm'
    music_dst = a.data / f'campaign-{a.target_slot}.music.pcm'
    try:
        data, old, _ = variant(src.read_bytes())
        if dst.exists() or music_dst.exists():
            raise ValueError(f'Slot {a.target_slot} ocupado; elige otro --target-slot (1 a 8). No se sobrescribe nada.')
        created = []
        try:
            with dst.open('xb') as f:
                created.append(dst)
                f.write(data)
            if music.is_file():
                with music_dst.open('xb') as f, music.open('rb') as source:
                    created.append(music_dst)
                    shutil.copyfileobj(source, f)
        except BaseException:
            for file in created: file.unlink(missing_ok=True)
            raise
    except (ValueError,OSError) as ex:
        p.exit(1, f'ERROR: {ex}\n')
    for k,v,w in zip(FIELDS, old, PROFILE): print(f'{k:14s} {v:5d} -> {w:5d}')
    print(f'Campaña A intacta: {src}\nCampaña B: {dst}')
    print('Música copiada' if music.is_file() else 'Sin música en la campaña de origen')
    print('En el menú selecciona KING PHYSICS B. No requiere recompilar.')

if __name__ == '__main__': main()
