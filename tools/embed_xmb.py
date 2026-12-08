#!/usr/bin/env python3
"""Validate and replace local XMB assets without changing the executable."""
import argparse
import hashlib
import os
from pathlib import Path
import struct
import tempfile
import zlib
import zipfile
import json

from pbp_info import metadata

PNG = b"\x89PNG\r\n\x1a\n"
MAX_PNG = 1024 * 1024

def read_png(path, size):
    return validate_png(path.read_bytes(), size)

def validate_png(raw, size):
    path = str(size)
    if len(raw) > MAX_PNG or not raw.startswith(PNG):
        raise ValueError(f"Invalid PNG: {path}")
    pos = 8
    found_idat = False
    idat = bytearray()
    first = True
    while pos + 12 <= len(raw):
        length, kind = struct.unpack_from(">I4s", raw, pos)
        end = pos + 12 + length
        if end > len(raw):
            raise ValueError(f"Truncated PNG: {path}")
        data = raw[pos+8:end-4]
        checksum = struct.unpack_from(">I", raw, end-4)[0]
        if zlib.crc32(kind + data) & 0xffffffff != checksum:
            raise ValueError(f"PNG CRC mismatch: {path}")
        if first:
            if kind != b"IHDR" or length != 13:
                raise ValueError("Missing IHDR")
            w, h, depth, color, compression, filtering, interlace = struct.unpack(">IIBBBBB", data)
            if (w, h) != size or depth != 8 or color not in (2, 6) or compression or filtering or interlace:
                raise ValueError(f"Unsupported PNG geometry or format: {path}; expected {size}")
            first = False
        elif kind == b"IDAT":
            found_idat = True
            idat.extend(data)
        elif kind == b"IEND":
            if length or not found_idat or end != len(raw):
                raise ValueError("Invalid PNG ending")
            # Bound inflation to the declared image dimensions. A CRC-valid
            # but invalid zlib stream is not a usable XMB texture.
            stride=1+w*(3 if color==2 else 4)
            expected=stride*h
            try:
                decoder=zlib.decompressobj()
                pixels=decoder.decompress(idat,expected+1)
            except zlib.error as e:
                raise ValueError("invalid PNG compressed data") from e
            if len(pixels)!=expected or not decoder.eof or decoder.unused_data or decoder.unconsumed_tail:
                raise ValueError("PNG decoded size or stream mismatch")
            if any(pixels[row*stride]>4 for row in range(h)):
                raise ValueError("invalid PNG row filter")
            return raw
        pos = end
    raise ValueError("Incomplete PNG")

def sections(raw):
    if len(raw) < 40 or raw[:4] != b"\0PBP":
        raise ValueError("Invalid PBP")
    offsets = struct.unpack_from("<8I", raw, 8)
    if offsets[0] != 40 or offsets[-1] > len(raw) or tuple(sorted(offsets)) != offsets:
        raise ValueError("Invalid PBP offsets")
    parts = [raw[a:b] for a, b in zip(offsets, (*offsets[1:], len(raw)))]
    if not parts[0] or not parts[6]:
        raise ValueError("Missing PARAM.SFO or executable")
    return parts

MAX_SOUND = 500_000

def sound_info(raw):
    """Bounded RIFF/ATRAC structural check, not a hardware decoder test."""
    if len(raw) < 12 or len(raw) > MAX_SOUND or raw[:4] != b"RIFF" or raw[8:12] != b"WAVE":
        raise ValueError("SND0 must be ATRAC in RIFF WAVE, <=500000 bytes")
    if struct.unpack_from("<I", raw, 4)[0] != len(raw)-8:
        raise ValueError("SND0 RIFF size mismatch")
    chunks = {}
    pos = 12
    while pos < len(raw):
        if pos+8 > len(raw):
            raise ValueError("truncated SND0 chunk")
        kind, n = struct.unpack_from("<4sI", raw, pos)
        start = pos+8
        end = start+n
        pos = end+(n&1)
        if pos > len(raw):
            raise ValueError("truncated SND0 payload")
        if kind in (b"fmt ", b"fact", b"data", b"smpl"):
            if kind in chunks:
                raise ValueError("duplicate SND0 chunk")
            chunks[kind] = raw[start:end]
    fmt, fact, audio = (chunks.get(k, b"") for k in (b"fmt ", b"fact", b"data"))
    if len(fmt) < 18 or len(fact) < 4 or not audio:
        raise ValueError("missing ATRAC format, sample count or data")
    tag, channels, rate, avg, align, bits, extra = struct.unpack_from("<HHIIHHH", fmt)
    if channels != 2 or rate != 44100 or not align or len(audio)%align or len(fmt)<18+extra:
        raise ValueError("unsupported SND0 audio geometry")
    if tag == 0x0270:
        frame_samples = 1024
    elif tag == 0xfffe and len(fmt)>=40 and fmt[24:40] == bytes.fromhex("bfaa23e958cb7144a119fffa01e4ce62"):
        frame_samples = 2048
    else:
        raise ValueError("SND0 is not supported ATRAC3/ATRAC3plus")
    samples = struct.unpack_from("<I", fact)[0]
    if not 0<samples<=55*rate or samples>len(audio)//align*frame_samples:
        raise ValueError("SND0 sample count exceeds duration/frame capacity")
    if b"smpl" in chunks:
        smpl=chunks[b"smpl"]
        if len(smpl)<36:
            raise ValueError("short SND0 loop chunk")
        loops=struct.unpack_from("<I",smpl,28)[0]
        if loops>1 or len(smpl)<36+24*loops:
            raise ValueError("invalid SND0 loop count")
        if loops:
            start,end=struct.unpack_from("<II",smpl,44)
            if not 0<=start<=end<samples:
                raise ValueError("SND0 loop outside sample range")
    return {"codec": "atrac3" if tag==0x270 else "atrac3plus",
            "samples":samples,"duration_seconds":round(samples/rate,3),"bytes":len(raw)}

def archive_assets(path):
    with zipfile.ZipFile(path) as z:
        entries=z.infolist()
        names=[e.filename for e in entries]
        if len(names)!=len(set(names)) or not {"ICON0.PNG","PIC1.PNG"}<=set(names) or set(names)-{"ICON0.PNG","PIC1.PNG","SND0.AT3"}:
            raise ValueError("XMB ZIP must contain exactly the named root assets (optional SND0)")
        for e in entries:
            cap=MAX_SOUND if e.filename=="SND0.AT3" else MAX_PNG
            if e.file_size>cap:
                raise ValueError("XMB archive entry exceeds limit")
        icon=validate_png(z.read("ICON0.PNG"),(144,80))
        picture=validate_png(z.read("PIC1.PNG"),(480,272))
        sound=z.read("SND0.AT3") if "SND0.AT3" in names else None
        if sound is not None:
            sound_info(sound)
        return icon,picture,sound

def embed(raw, icon, picture, sound=None):
    metadata(raw)
    original = sections(raw)
    parts = original.copy()
    parts[1], parts[4] = icon, picture
    if sound is not None:
        sound_info(sound)
        parts[5] = sound
        if len(parts[2])+len(sound)>MAX_SOUND:
            raise ValueError('ICON1 and SND0 exceed combined budget')
    offsets = []
    pos = 40
    for part in parts:
        offsets.append(pos)
        pos += len(part)
    result = raw[:8] + struct.pack("<8I", *offsets) + b"".join(parts)
    actual = sections(result)
    if actual != parts or any(actual[i] != original[i] for i in ((0, 2, 3, 5, 6, 7) if sound is None else (0, 2, 3, 6, 7))):
        raise ValueError("PBP integrity check failed")
    metadata(result)
    return result

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("eboot", type=Path)
    parser.add_argument("icon", type=Path,nargs="?")
    parser.add_argument("picture", type=Path,nargs="?")
    parser.add_argument("--archive",type=Path)
    parser.add_argument("--snd0",type=Path)
    parser.add_argument("--report",type=Path)
    args = parser.parse_args()
    try:
        raw = args.eboot.read_bytes()
        if args.archive and not args.icon and not args.picture:
            icon,picture,sound=archive_assets(args.archive)
        elif not args.archive and args.icon and args.picture:
            icon,picture,sound=read_png(args.icon,(144,80)),read_png(args.picture,(480,272)),None
        else:
            raise ValueError("provide --archive OR both PNG paths")
        if args.snd0:
            if sound is not None:
                raise ValueError("duplicate audio source")
            if args.snd0.stat().st_size>MAX_SOUND:
                raise ValueError("SND0 too large")
            sound=args.snd0.read_bytes()
        result=embed(raw,icon,picture,sound)
        parts=sections(result)
        report={"status":"structural_pass","icon": [144,80],"picture":[480,272],
                "sound":sound_info(parts[5]) if parts[5] else None,
                "sections":[{"index":i,"bytes":len(p),"sha256":hashlib.sha256(p).hexdigest()} for i,p in enumerate(parts)],
                "executable_preserved":parts[6]==sections(raw)[6],
                "pbp_sha256":hashlib.sha256(result).hexdigest(),
                "hardware_playback":"unverified"}
        if args.report and args.report.exists():
            raise ValueError("report already exists")
        # Atomic replacement; never touch the source SDK build.
        with tempfile.NamedTemporaryFile(dir=args.eboot.parent, delete=False) as temp:
            temporary = Path(temp.name)
            temp.write(result)
        try:
            if temporary.read_bytes() != result:
                raise ValueError("Written PBP differs")
            os.replace(temporary, args.eboot)
        finally:
            temporary.unlink(missing_ok=True)
        if args.report:
            with args.report.open("x",encoding="utf-8") as f:json.dump(report,f,indent=2)
        print("XMB_OK ICON0=144x80 PIC1=480x272 SND0="+("present" if parts[5] else "absent"))
        print("EXECUTABLE_SHA256=" + hashlib.sha256(sections(result)[6]).hexdigest())
        print("PBP_SHA256=" + hashlib.sha256(result).hexdigest())
    except (OSError, ValueError, struct.error, zipfile.BadZipFile) as error:
        parser.exit(1, f"XMB packaging: {error}\n")

if __name__ == "__main__":
    main()
