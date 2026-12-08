#!/usr/bin/env python3
"""Reconcile the known conservative-solid slope fallback with a pinned PC reference."""
import argparse
import collections
import hashlib
import json
import pathlib
import struct
import tempfile

ROWS = 43 * 45
MATERIALS = 13
VALID = (1 << 60) - 1
REFERENCE_SHA = 'd792b0807c49dc56c86bfe0101e65129b8d9a06813491debaea80ee97ea202bb'
EXPECTED = {40: (1, 1, 0, 0), 39: (1, 1, 0, 0), 38: (1, 3, 4, 2),
            37: (2, 0, 2, 5), 36: (0, 0, 1, 1)}


def checksum(body):
    h = 2166136261
    for byte in body:
        h = ((h ^ byte) * 16777619) & 0xffffffff
    return h


def decode_terrain(blob):
    if len(blob) != 20 + MATERIALS * ROWS * 8:
        raise ValueError('unexpected terrain size')
    magic, n, fingerprint, count, digest = struct.unpack_from('<4s4I', blob)
    if (magic, n, count) != (b'JKT1', 43, MATERIALS) or checksum(blob[20:]) != digest:
        raise ValueError('invalid terrain header or checksum')
    masks = [list(struct.unpack_from(f'<{ROWS}Q', blob, 20+k*ROWS*8)) for k in range(MATERIALS)]
    if any(word & ~VALID for mask in masks for word in mask):
        raise ValueError('terrain mask outside room')
    return fingerprint, masks


def decode_reference(blob):
    if len(blob) < 16 + 7*ROWS*8 + 43:
        raise ValueError('truncated reference')
    magic, n, cases, _ = struct.unpack_from('<4s3I', blob)
    if (magic, n) != (b'JK53', ROWS) or not 0 < cases <= 200:
        raise ValueError('invalid reference header')
    masks = [struct.unpack_from(f'<{ROWS}Q', blob, 16+k*ROWS*8) for k in range(7)]
    if any(word & ~VALID for mask in masks for word in mask):
        raise ValueError('reference mask outside room')
    return masks


def reconcile(terrain, reference):
    fingerprint, masks = decode_terrain(terrain)
    pc = decode_reference(reference)
    changes = []
    counts = collections.Counter()
    for r in range(ROWS):
        extra = masks[0][r] & ~pc[0][r]
        if pc[0][r] & ~masks[0][r]:
            raise ValueError('unexpected missing solid')
        missing = 0
        for k in range(1, 5):
            if masks[k][r] & ~pc[k][r]:
                raise ValueError('unexpected extra slope')
            diff = pc[k][r] & ~masks[k][r]
            if diff & missing:
                raise ValueError('overlapping slope corrections')
            missing |= diff
            while diff:
                bit = diff & -diff
                c = bit.bit_length()-1
                screen = 43-r//45
                if any(masks[j][r] & bit for j in range(1, MATERIALS)):
                    raise ValueError('correction overlaps an existing material')
                counts[screen, k] += 1
                changes.append({'screen': screen, 'x': c, 'y': r%45, 'from': 0, 'to': k})
                diff ^= bit
        if extra != missing or masks[5][r] != pc[5][r] or masks[6][r] != pc[6][r]:
            raise ValueError(f'unexpected difference at row {r}')
    expected = {(s, k): n for s, ns in EXPECTED.items() for k, n in enumerate(ns, 1) if n}
    if changes and dict(counts) != expected:
        raise ValueError('difference is not the complete known 25-cell fallback')
    for cell in changes:
        r = (43-cell['screen'])*45+cell['y']
        bit = 1 << cell['x']
        masks[0][r] &= ~bit
        masks[cell['to']][r] |= bit
    if any(tuple(masks[k]) != pc[k] for k in range(7)):
        raise ValueError('post-repair geometry mismatch')
    body = b''.join(struct.pack(f'<{ROWS}Q', *mask) for mask in masks)
    result = struct.pack('<4s4I', b'JKT1', 43, fingerprint, MATERIALS, checksum(body))+body
    return result, changes


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('terrain', type=pathlib.Path)
    parser.add_argument('reference', type=pathlib.Path)
    parser.add_argument('report', type=pathlib.Path)
    a = parser.parse_args()
    if len({p.resolve() for p in (a.terrain, a.reference, a.report)}) != 3:
        parser.error('terrain, reference and report must be distinct files')
    if a.report.exists():
        parser.error('report already exists')
    original, ref = a.terrain.read_bytes(), a.reference.read_bytes()
    sha = lambda b: hashlib.sha256(b).hexdigest()
    if sha(ref) != REFERENCE_SHA:
        raise ValueError('reference SHA-256 not approved')
    result, changes = reconcile(original, ref)
    report = {'status': 'reference_normalized' if changes else 'already_matches_reference',
              'reference_sha256': sha(ref), 'before_sha256': sha(original),
              'after_sha256': sha(result), 'changed_cells': len(changes), 'cells': changes,
              'note': 'Reference-informed correction, not an independent reconstruction of the original atlas.'}
    if changes:
        temporary = None
        try:
            with tempfile.NamedTemporaryFile(dir=a.terrain.parent, delete=False) as f:
                temporary = pathlib.Path(f.name)
                f.write(result)
            temporary.replace(a.terrain)
        finally:
            if temporary:
                temporary.unlink(missing_ok=True)
    with a.report.open('x', encoding='utf-8') as f:
        json.dump(report, f, indent=2)
    print('TERRAIN_RECONCILE:', report['status'], len(changes))


if __name__ == '__main__':
    main()
