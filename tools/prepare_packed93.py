#!/usr/bin/env python3
"""Prepare optional, lossless local PSP parallax sidecars. Never replace originals."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import struct
import tempfile

TILE = 64
BLOCK = 16384
HEADER = 512
LIMIT = 2 * 1024 * 1024
SCREENS = (4,5,6,*range(14,26),40,41,42)

def checksum(raw):
    h = 2166136261
    for b in raw:
        h = ((h ^ b) * 16777619) & 0xffffffff
    return h

def encode_block(raw):
    if not raw or len(raw) > BLOCK or len(raw) % TILE:
        raise ValueError("invalid tile block")
    count = len(raw) // TILE
    mask = bytearray((count + 7) // 8)
    data = bytearray()
    seen = {}
    for i in range(count):
        tile = raw[i*TILE:(i+1)*TILE]
        if tile in seen:
            mask[i//8] |= 1 << (i%8)
            data.append(seen[tile])
        else:
            seen[tile] = i
            data.extend(tile)
    return bytes(mask + data) if len(mask)+len(data) < len(raw) else raw

def decode_block(raw, size):
    if not 0 < size <= BLOCK or size % TILE or not 0 < len(raw) <= size:
        raise ValueError("invalid packed tile block")
    if len(raw) == size:
        return raw
    count = size // TILE
    mask = (count + 7) // 8
    if len(raw)<mask or (count%8 and raw[mask-1]>>(count%8)):
        raise ValueError("invalid tile mask")
    at = mask
    out = bytearray()
    for i in range(count):
        if raw[i//8] & (1 << (i%8)):
            if at >= len(raw) or raw[at] >= i:
                raise ValueError("invalid tile reference")
            ref = raw[at]*TILE
            out.extend(out[ref:ref+TILE])
            at += 1
        else:
            if len(raw)-at < TILE:
                raise ValueError("truncated literal")
            out.extend(raw[at:at+TILE])
            at += TILE
    if at != len(raw):
        raise ValueError("trailing tile bytes")
    return bytes(out)

def source_header(raw, screen):
    if len(raw)<HEADER:
        raise ValueError("truncated parallax")
    magic, number, count, length = struct.unpack_from("<4sIII",raw)
    if magic!=b"JK19" or number!=screen or screen not in SCREENS or not 1<=count<=8 or not 2*512*384*2<=length<=LIMIT or len(raw)!=HEADER+length or length%TILE:
        raise ValueError("invalid parallax source")
    return raw[:HEADER]

def encode(raw, screen):
    head = source_header(raw, screen)
    out = bytearray(b"JK93"+head)
    for at in range(HEADER,len(raw),BLOCK):
        block=encode_block(raw[at:at+BLOCK])
        out.extend(struct.pack("<II",len(block),checksum(block)))
        out.extend(block)
    return bytes(out)

def decode(raw, screen):
    if len(raw)<4+HEADER or raw[:4]!=b"JK93":
        raise ValueError("invalid packed header")
    head=raw[4:4+HEADER]
    length=struct.unpack_from("<I",head,12)[0]
    if length>LIMIT or length%TILE:
        raise ValueError("invalid packed payload length")
    out=bytearray(head)
    at=4+HEADER
    while len(out)<HEADER+length:
        if len(raw)-at<8:
            raise ValueError("truncated block header")
        stored,check=struct.unpack_from("<II",raw,at)
        at+=8
        size=min(BLOCK,HEADER+length-len(out))
        if not 0<stored<=size or stored>len(raw)-at:
            raise ValueError("invalid block size")
        block=raw[at:at+stored]
        if checksum(block)!=check:
            raise ValueError("packed block checksum mismatch")
        out.extend(decode_block(block,size))
        at+=stored
    if at!=len(raw):
        raise ValueError("trailing packed bytes")
    source_header(out,screen)
    return bytes(out)

def prepare(data):
    rows=[]
    for screen in SCREENS:
        source=data/f"parallax19-{screen:02d}.bin"
        target=data/f"parallax93-{screen:02d}.bin"
        # Reuse only a byte-exact derivative of the current original. This
        # avoids recompression on every isolated staging run.
        if source.is_symlink():
            raise ValueError("symlink parallax source")
        if not source.is_file():
            target.unlink(missing_ok=True)
            continue
        if source.stat().st_size>HEADER+LIMIT:
            raise ValueError("oversized source")
        raw=source.read_bytes()
        packed=None
        if not target.is_symlink() and target.is_file() and target.stat().st_size*100<=len(raw)*85:
            try:
                cached=target.read_bytes()
                if decode(cached,screen)==raw:
                    packed=cached
            except ValueError:
                pass
        reused=packed is not None
        if not reused:
            packed=encode(raw,screen)
            if decode(packed,screen)!=raw:
                raise ValueError("lossless roundtrip failed")
        use=len(packed)*100<=len(raw)*85
        if use and not reused:
            with tempfile.NamedTemporaryFile(dir=data,delete=False) as handle:
                tmp=Path(handle.name)
                handle.write(packed)
            try:
                os.replace(tmp,target)
            finally:
                tmp.unlink(missing_ok=True)
        if not use:
            target.unlink(missing_ok=True)
        rows.append({"screen":screen,"raw_bytes":len(raw),"packed_bytes":len(packed),
                     "selected":use,"reused":reused,"raw_sha256":hashlib.sha256(raw).hexdigest(),
                     "packed_sha256":hashlib.sha256(packed).hexdigest()})
    return {"format":"JK93","status":"byte_exact_roundtrip","screens":rows}

if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("data",type=Path)
    p.add_argument("--report",type=Path,required=True)
    a=p.parse_args()
    result=prepare(a.data)
    a.report.write_text(json.dumps(result,indent=2),encoding="utf-8")
    print("PACKED93_OK",sum(r["selected"] for r in result["screens"]),"selected sidecars")
